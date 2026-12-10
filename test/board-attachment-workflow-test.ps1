[CmdletBinding()]
param(
  [string] $BaseUri = 'http://nx4k-esp32.local.mesh',
  [ValidateRange(10, 30)]
  [int] $PostCount = 12,
  [switch] $PreflightOnly
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Net.Http

$script:ApiBase = "$($BaseUri.TrimEnd('/'))/msg-board/api"
$script:RetryDelays = @(250, 500, 1000, 2000, 4000, 4000, 4000, 4000)
$script:BusyRetries = 0
$script:ContentionWaves = 0
$script:ContentionPosts = 0
$script:ContentionReads = 0
$script:ContentionWriterClient = $null
$script:ContentionReaderClient = $null
$script:CommunityAuthors = @()
$script:SecureAdminPassword = $null
$script:CreatedMessageIds = [System.Collections.Generic.List[uint32]]::new()
$script:AttachmentIds = [System.Collections.Generic.List[string]]::new()
$handler = [System.Net.Http.HttpClientHandler]::new()
$handler.CookieContainer = [System.Net.CookieContainer]::new()
$handler.UseCookies = $true
$script:Client = [System.Net.Http.HttpClient]::new($handler)
$script:Client.Timeout = [TimeSpan]::FromMinutes(2)
$runId = '{0}-{1}' -f (Get-Date -Format 'yyyyMMdd-HHmmss'), ([guid]::NewGuid().ToString('N').Substring(0, 8))
$script:RunTag = "ATTACHMENT-WORKFLOW-$runId"
$script:Author = "TEST-$runId"
$testFailure = $null
$cleanupFailures = [System.Collections.Generic.List[string]]::new()

function Invoke-Api {
  param(
    [Parameter(Mandatory)] [string] $Method,
    [Parameter(Mandatory)] [string] $Path,
    [System.Net.Http.HttpContent] $Content
  )

  $request = [System.Net.Http.HttpRequestMessage]::new(
    [System.Net.Http.HttpMethod]::new($Method), "$script:ApiBase$Path")
  if ($null -ne $Content) {
    $request.Content = $Content
  }
  $response = $null
  try {
    $response = $script:Client.SendAsync($request).GetAwaiter().GetResult()
    [pscustomobject]@{
      StatusCode = [int]$response.StatusCode
      Body = $response.Content.ReadAsStringAsync().GetAwaiter().GetResult()
    }
  }
  finally {
    if ($null -ne $response) { $response.Dispose() }
    $request.Dispose()
  }
}

function Get-ApiJson {
  param([Parameter(Mandatory)] [string] $Path)

  for ($attempt = 0; $attempt -le $script:RetryDelays.Count; $attempt++) {
    $response = Invoke-Api -Method GET -Path $Path
    if ($response.StatusCode -eq 200) {
      return $response.Body | ConvertFrom-Json
    }
    if ($response.StatusCode -eq 503) {
      $detail = $response.Body | ConvertFrom-Json
      if ($detail.error -eq 'board_busy' -and $attempt -lt $script:RetryDelays.Count) {
        $script:BusyRetries++
        Start-Sleep -Milliseconds $script:RetryDelays[$attempt]
        continue
      }
    }
    throw "GET $Path returned HTTP $($response.StatusCode): $($response.Body)"
  }
}

function Connect-Admin {
  $status = Get-ApiJson -Path '/admin/status'
  if ($status.authenticated) { return }
  if ($null -eq $script:SecureAdminPassword) {
    throw 'Admin authentication is required to clean up the test data.'
  }

  $passwordPointer = [Runtime.InteropServices.Marshal]::SecureStringToBSTR(
    $script:SecureAdminPassword)
  try {
    $password = [Runtime.InteropServices.Marshal]::PtrToStringBSTR($passwordPointer)
    $login = Invoke-Form -Method POST -Path '/admin/login' -Fields @{ password = $password }
  }
  finally {
    [Runtime.InteropServices.Marshal]::ZeroFreeBSTR($passwordPointer)
    $password = $null
  }
  if ($login.StatusCode -ne 200) {
    throw "Admin login failed with HTTP $($login.StatusCode): $($login.Body)"
  }
  if (-not (Get-ApiJson -Path '/admin/status').authenticated) {
    throw 'The board did not establish an administrator session.'
  }
}

function Wait-ForAdminSession {
  param([int] $Attempts = 30)

  $lastError = $null
  for ($attempt = 0; $attempt -lt $Attempts; $attempt++) {
    try {
      Connect-Admin
      return $true
    }
    catch {
      $lastError = $_.Exception.Message
      if ($lastError -like 'Admin login failed with HTTP*') { break }
      if ($attempt -lt ($Attempts - 1)) { Start-Sleep -Seconds 2 }
    }
  }
  $script:CleanupFailures.Add(
    "Could not restore the board admin session for cleanup: $lastError")
  return $false
}

function New-FormContent {
  param([Parameter(Mandatory)] [hashtable] $Fields)

  $values = [System.Collections.Generic.Dictionary[string, string]]::new()
  foreach ($key in $Fields.Keys) {
    $values[$key] = [string]$Fields[$key]
  }
  [System.Net.Http.FormUrlEncodedContent]::new($values)
}

function Invoke-Form {
  param(
    [Parameter(Mandatory)] [string] $Method,
    [Parameter(Mandatory)] [string] $Path,
    [Parameter(Mandatory)] [hashtable] $Fields
  )

  $content = New-FormContent -Fields $Fields
  try {
    Invoke-Api -Method $Method -Path $Path -Content $content
  }
  finally {
    $content.Dispose()
  }
}

function Get-ApiBytes {
  param([Parameter(Mandatory)] [string] $Path)

  for ($attempt = 0; $attempt -le $script:RetryDelays.Count; $attempt++) {
    $response = $script:Client.GetAsync("$script:ApiBase$Path").GetAwaiter().GetResult()
    try {
      $statusCode = [int]$response.StatusCode
      $bytes = $response.Content.ReadAsByteArrayAsync().GetAwaiter().GetResult()
    }
    finally {
      $response.Dispose()
    }

    if ($statusCode -eq 503 -and
        [Text.Encoding]::UTF8.GetString($bytes) -eq 'SD storage busy' -and
        $attempt -lt $script:RetryDelays.Count) {
      $script:BusyRetries++
      Start-Sleep -Milliseconds $script:RetryDelays[$attempt]
      continue
    }
    return [pscustomobject]@{ StatusCode = $statusCode; Bytes = $bytes }
  }
}

function Get-Sha256 {
  param([Parameter(Mandatory)] [byte[]] $Bytes)

  $sha = [System.Security.Cryptography.SHA256]::Create()
  try {
    [Convert]::ToBase64String($sha.ComputeHash($Bytes))
  }
  finally {
    $sha.Dispose()
  }
}

function Start-ContentionPost {
  param([Parameter(Mandatory)] [pscustomobject] $Request)

  $content = New-FormContent -Fields $Request.Fields
  $httpRequest = [System.Net.Http.HttpRequestMessage]::new(
    [System.Net.Http.HttpMethod]::Post, "$script:ApiBase/messages")
  $httpRequest.Content = $content
  $Request.HttpRequest = $httpRequest
  $Request.Task = $Request.Client.SendAsync($httpRequest)
}

function Start-ContentionWave {
  if ($script:ContentionWaves -ge 2) { return @() }

  $requests = [System.Collections.Generic.List[object]]::new()
  $path = '/messages?limit=100'
  $requests.Add([pscustomobject]@{
    Client = $script:ContentionReaderClient
    Path = $path
    Task = $script:ContentionReaderClient.GetAsync("$script:ApiBase$path")
    Kind = 'read'
    HttpRequest = $null
  })

  $userIndex = ($script:ContentionWaves + 1) % $script:CommunityAuthors.Count
  $fields = @{
    name = $script:CommunityAuthors[$userIndex]
    text = "$script:RunTag-concurrent-user-$($script:ContentionWaves + 1)"
    priority = 'green'
  }
  $post = [pscustomobject]@{
    Client = $script:ContentionWriterClient
    Path = '/messages'
    Task = $null
    Kind = 'post'
    Fields = $fields
    HttpRequest = $null
  }
  Start-ContentionPost -Request $post
  $requests.Add($post)
  $script:ContentionWaves++
  $requests.ToArray()
}

function Complete-ContentionWave {
  param([Parameter(Mandatory)] [object[]] $Requests)

  foreach ($request in $Requests) {
    for ($attempt = 0; $attempt -le $script:RetryDelays.Count; $attempt++) {
      $response = $null
      $retryBusy = $false
      try {
        $response = $request.Task.GetAwaiter().GetResult()
        $statusCode = [int]$response.StatusCode
        $bytes = $response.Content.ReadAsByteArrayAsync().GetAwaiter().GetResult()
        $body = [Text.Encoding]::UTF8.GetString($bytes)
        if ($request.Kind -eq 'post' -and $statusCode -eq 202) {
          $result = $body | ConvertFrom-Json
          if (-not $result.accepted -or -not $result.id) {
            throw "Concurrent user post returned an invalid success response: $body"
          }
          $script:CreatedMessageIds.Add([uint32]$result.id)
          $script:ContentionPosts++
          break
        }
        if ($request.Kind -eq 'read' -and $statusCode -eq 200) {
          if ($request.Path -like '/messages*') {
            $result = $body | ConvertFrom-Json
            if ($null -eq $result.p) { throw 'Concurrent reader received an invalid message list.' }
          }
          elseif ($bytes.Length -eq 0) {
            throw 'Concurrent reader received an empty image preview.'
          }
          $script:ContentionReads++
          break
        }

        $detail = $body | ConvertFrom-Json -ErrorAction SilentlyContinue
        $busy = $statusCode -eq 503 -and (
          $detail.error -eq 'board_busy' -or
          $detail.error -eq 'upload_busy' -or
          $body -eq 'SD storage busy')
        if (-not $busy -or $attempt -ge $script:RetryDelays.Count) {
          throw "Concurrent $($request.Kind) request $($request.Path) returned HTTP ${statusCode}: $body"
        }
        $retryBusy = $true
      }
      finally {
        if ($null -ne $response) { $response.Dispose() }
        if ($null -ne $request.HttpRequest) {
          $request.HttpRequest.Dispose()
          $request.HttpRequest = $null
        }
      }

      if ($retryBusy) {
        $script:BusyRetries++
        Start-Sleep -Milliseconds $script:RetryDelays[$attempt]
        if ($request.Kind -eq 'post') {
          Start-ContentionPost -Request $request
        }
        else {
          $request.Task = $request.Client.GetAsync("$script:ApiBase$($request.Path)")
        }
      }
    }
  }
}

function New-AttachmentId {
  $id = [guid]::NewGuid().ToString('N')
  $script:AttachmentIds.Add($id)
  $id
}

function Send-UploadPart {
  param(
    [Parameter(Mandatory)] [string] $Id,
    [Parameter(Mandatory)] [ValidateSet('data', 'preview')] [string] $Part,
    [Parameter(Mandatory)] [byte[]] $Bytes
  )

  for ($attempt = 0; $attempt -le $script:RetryDelays.Count; $attempt++) {
    $content = [System.Net.Http.ByteArrayContent]::new($Bytes)
    $content.Headers.ContentType =
      [System.Net.Http.Headers.MediaTypeHeaderValue]::new('application/octet-stream')
    $contentionWave = if ($Part -eq 'data') { @(Start-ContentionWave) } else { @() }
    try {
      $response = Invoke-Api -Method POST `
        -Path "/attachments/upload?id=$Id&part=$Part" -Content $content
    }
    finally {
      try {
        if ($contentionWave.Count -gt 0) {
          Complete-ContentionWave -Requests $contentionWave
        }
      }
      finally {
        $content.Dispose()
      }
    }

    if ($response.StatusCode -eq 201) {
      return
    }
    $detail = $response.Body | ConvertFrom-Json
    if ($detail.error -ne 'upload_busy' -or $attempt -ge $script:RetryDelays.Count) {
      throw "Upload $Part for $Id failed with HTTP $($response.StatusCode): $($response.Body)"
    }
    $script:BusyRetries++
    Start-Sleep -Milliseconds $script:RetryDelays[$attempt]
  }
}

function Upload-TestImage {
  param([Parameter(Mandatory)] [string] $Id)

  Send-UploadPart -Id $Id -Part data -Bytes $script:ImageBytes
  Send-UploadPart -Id $Id -Part preview -Bytes $script:PreviewBytes
}

function Send-TestMessage {
  param(
    [Parameter(Mandatory)] [string] $Text,
    [Parameter(Mandatory)] [string] $Label,
    [string] $Name = $script:Author
  )

  for ($attempt = 0; $attempt -le $script:RetryDelays.Count; $attempt++) {
    $response = Invoke-Form -Method POST -Path '/messages' -Fields @{
      name = $Name
      text = $Text
      priority = 'green'
    }
    if ($response.StatusCode -eq 202) {
      $result = $response.Body | ConvertFrom-Json
      if (-not $result.accepted -or -not $result.id) {
        throw "$Label returned an invalid success response: $($response.Body)"
      }
      $messageId = [uint32]$result.id
      $script:CreatedMessageIds.Add($messageId)
      return $messageId
    }
    if ($response.StatusCode -eq 503) {
      $detail = $response.Body | ConvertFrom-Json
      if ($detail.error -eq 'board_busy' -and $attempt -lt $script:RetryDelays.Count) {
        $script:BusyRetries++
        Start-Sleep -Milliseconds $script:RetryDelays[$attempt]
        continue
      }
    }
    throw "$Label was rejected with HTTP $($response.StatusCode): $($response.Body)"
  }
}

function Get-Messages {
  (Get-ApiJson -Path '/messages?limit=100').p
}

function Get-TestMessage {
  param([Parameter(Mandatory)] [uint32] $Id)

  $message = @(Get-Messages | Where-Object { [uint32]$_.i -eq $Id } | Select-Object -First 1)
  if ($message.Count -ne 1) {
    throw "Test message $Id was not found on the board."
  }
  $message[0]
}

function Wait-ForMutation {
  $deadline = [DateTime]::UtcNow.AddSeconds(90)
  while ([DateTime]::UtcNow -lt $deadline) {
    $status = Get-ApiJson -Path '/admin/message/mutation/status'
    if ($status.state -eq 'done') { return }
    if ($status.state -eq 'failed') {
      throw 'The board reported that the message mutation failed.'
    }
    if ($status.state -ne 'processing' -and $status.state -ne 'idle') {
      throw "Unexpected message mutation state: $($status.state)"
    }
    Start-Sleep -Milliseconds 250
  }
  throw 'Timed out waiting for the board message mutation.'
}

function Set-TestMessage {
  param(
    [Parameter(Mandatory)] [uint32] $Id,
    [Parameter(Mandatory)] [string] $Text,
    [string] $Name = $script:Author
  )

  for ($attempt = 0; $attempt -le 8; $attempt++) {
    $response = Invoke-Form -Method POST -Path "/admin/message?id=$Id" -Fields @{
      name = $Name
      text = $Text
      priority = 'green'
    }
    if ($response.StatusCode -eq 202) {
      Wait-ForMutation
      return
    }
    if ($response.StatusCode -ne 409 -or $attempt -eq 8) {
      throw "Could not edit test message $Id (HTTP $($response.StatusCode)): $($response.Body)"
    }
    $detail = $response.Body | ConvertFrom-Json
    if ($detail.error -ne 'board_busy') {
      throw "Could not edit test message ${Id}: $($response.Body)"
    }
    Wait-ForMutation
    Start-Sleep -Milliseconds 250
  }
}

function Remove-TestMessage {
  param([Parameter(Mandatory)] [uint32] $Id)

  for ($attempt = 0; $attempt -le 8; $attempt++) {
    $response = Invoke-Api -Method DELETE -Path "/admin/message?id=$Id"
    if ($response.StatusCode -eq 202) {
      Wait-ForMutation
      return
    }
    if ($response.StatusCode -ne 409 -or $attempt -eq 8) {
      throw "Could not remove test message $Id (HTTP $($response.StatusCode)): $($response.Body)"
    }
    $detail = $response.Body | ConvertFrom-Json
    if ($detail.error -ne 'board_busy') {
      throw "Could not remove test message ${Id}: $($response.Body)"
    }
    Wait-ForMutation
    Start-Sleep -Milliseconds 250
  }
}

function Assert-ImageMatches {
  param([Parameter(Mandatory)] [string] $Id)

  $response = Get-ApiBytes -Path "/attachments/file?id=$Id"
  if ($response.StatusCode -ne 200) {
    throw "Accepted image $Id could not be downloaded (HTTP $($response.StatusCode))."
  }
  if ((Get-Sha256 -Bytes $response.Bytes) -ne $script:ImageHash) {
    throw "Accepted image $Id does not match the uploaded bytes."
  }
}

function Assert-ImageRemoved {
  param([Parameter(Mandatory)] [string] $Id)

  $deadline = [DateTime]::UtcNow.AddSeconds(30)
  while ([DateTime]::UtcNow -lt $deadline) {
    $response = Get-ApiBytes -Path "/attachments/file?id=$Id"
    if ($response.StatusCode -eq 404) { return }
    if ($response.StatusCode -ne 200) {
      throw "Image $Id returned unexpected HTTP $($response.StatusCode) after removal."
    }
    Start-Sleep -Milliseconds 500
  }
  throw "Image $Id was still available after the message stopped referencing it."
}

function Remove-StagedTestAttachments {
  foreach ($id in $script:AttachmentIds) {
    $removed = $false
    for ($attempt = 0; $attempt -le $script:RetryDelays.Count; $attempt++) {
      $response = Invoke-Api -Method DELETE -Path "/attachments/staged?id=$id"
      if ($response.StatusCode -eq 200) {
        $removed = $true
        break
      }
      if ($response.StatusCode -eq 503 -and $attempt -lt $script:RetryDelays.Count) {
        $detail = $response.Body | ConvertFrom-Json
        if ($detail.error -eq 'board_busy') {
          $script:BusyRetries++
          Start-Sleep -Milliseconds $script:RetryDelays[$attempt]
          continue
        }
      }
      break
    }
    if (-not $removed) {
      $script:CleanupFailures.Add("Could not remove staged parts for test attachment $id.")
    }
  }
}

try {
  Write-Host "Target: $BaseUri"
  Write-Host "This test creates $PostCount temporary posts with a large image, then adds and removes images on test posts."

  $board = Get-ApiJson -Path '/status'
  $clock = Get-ApiJson -Path '/time'
  $attachmentStatus = Get-ApiJson -Path '/attachments/status'
  if (-not $board.board_ready) { throw 'The message board is not ready.' }
  if (-not $clock.valid) { throw 'The device clock is not valid; refusing to create test posts.' }
  if (-not $attachmentStatus.available) { throw 'SD attachment storage is not available.' }

  $existingMessages = @(Get-Messages)
  $source = $null
  foreach ($message in $existingMessages) {
    $matches = [regex]::Matches($message.m, '!\[[^\]]*\]\(attachment:([0-9a-f]{32})\)')
    foreach ($match in $matches) {
      $id = $match.Groups[1].Value
      $attachment = @($message.a | Where-Object { $_.id -eq $id } | Select-Object -First 1)
      if ($attachment.Count -eq 1 -and $attachment[0].previewSize -gt 0 -and
          $attachment[0].size -ge 2500000 -and $attachment[0].size -le 6000000) {
        $source = [pscustomobject]@{ Id = $id; Size = [int]$attachment[0].size }
        break
      }
    }
    if ($null -ne $source) { break }
  }
  if ($null -eq $source) {
    throw 'No existing image between 2.5 MB and 6 MB with a preview was found; refusing to run a weaker test.'
  }

  $imageResponse = Get-ApiBytes -Path "/attachments/file?id=$($source.Id)"
  $previewResponse = Get-ApiBytes -Path "/attachments/file?id=$($source.Id)&preview=1"
  if ($imageResponse.StatusCode -ne 200 -or $imageResponse.Bytes.Length -ne $source.Size) {
    throw 'Could not read the full test image from the board.'
  }
  if ($previewResponse.StatusCode -ne 200 -or $previewResponse.Bytes.Length -gt 32768) {
    throw "Preview request returned HTTP $($previewResponse.StatusCode) with $($previewResponse.Bytes.Length) bytes."
  }
  $script:ImageBytes = $imageResponse.Bytes
  $script:PreviewBytes = $previewResponse.Bytes
  $script:ImageHash = Get-Sha256 -Bytes $script:ImageBytes

  if ($PreflightOnly) {
    Write-Host ("Preflight passed: board ready, clock valid, SD available, {0:N1} MB image and preview readable." -f `
      ($script:ImageBytes.Length / 1MB) ) -ForegroundColor Green
    return
  }

  $script:SecureAdminPassword =
    Read-Host 'Admin password (input is hidden; held only in memory for cleanup)' -AsSecureString
  Connect-Admin
  $script:CommunityAuthors = @("T1-$runId", "T2-$runId")
  foreach ($role in @('writer', 'reader')) {
    $handler = [System.Net.Http.HttpClientHandler]::new()
    $handler.UseCookies = $false
    $client = [System.Net.Http.HttpClient]::new($handler)
    $client.Timeout = [TimeSpan]::FromMinutes(2)
    if ($role -eq 'writer') { $script:ContentionWriterClient = $client }
    else { $script:ContentionReaderClient = $client }
  }

  Write-Host ("Using existing {0:N1} MB image; each upload gets a fresh attachment ID." -f ($script:ImageBytes.Length / 1MB))
  Write-Host 'Two users alternate image posts. During the first two uploads, one other post and one list read overlap, then wait/retry if busy.'
  Write-Host 'Concurrency is limited to one upload, one community post, and one reader request.'
  Write-Host "Creating $PostCount image posts across those users."
  $basePosts = [System.Collections.Generic.List[object]]::new()
  for ($index = 1; $index -le $PostCount; $index++) {
    $id = New-AttachmentId
    Upload-TestImage -Id $id
    $text = "$script:RunTag-base-$('{0:D2}' -f $index)`n`n![workflow-image.jpg](attachment:$id)"
    $userIndex = ($index - 1) % $script:CommunityAuthors.Count
    $author = $script:CommunityAuthors[$userIndex]
    $messageId = Send-TestMessage -Text $text -Label "Image post $index" -Name $author
    $basePosts.Add([pscustomobject]@{
      MessageId = $messageId
      AttachmentId = $id
      Text = $text
      Author = $author
    })
    $saved = Get-TestMessage -Id $messageId
    if ($saved.u -ne $author -or $saved.m -notmatch [regex]::Escape("attachment:$id")) {
      throw "Image post $index was not visible with the expected author and attachment."
    }
    Write-Host ("  created image post {0}/{1} (message {2})" -f $index, $PostCount, $messageId)
  }

  $addTarget = $basePosts[0]
  $addedImageId = New-AttachmentId
  Upload-TestImage -Id $addedImageId
  Set-TestMessage -Id $addTarget.MessageId `
    -Text "$($addTarget.Text)`n`n![added-image.jpg](attachment:$addedImageId)" `
    -Name $addTarget.Author
  $editedWithImage = Get-TestMessage -Id $addTarget.MessageId
  if ($editedWithImage.m -notmatch [regex]::Escape("attachment:$addedImageId")) {
    throw 'The added image reference was not present after the message edit.'
  }
  Write-Host "  added a second image to message $($addTarget.MessageId)"

  $removeTarget = $basePosts[1]
  Set-TestMessage -Id $removeTarget.MessageId `
    -Text "$script:RunTag-image-removed" -Name $removeTarget.Author
  $editedWithoutImage = Get-TestMessage -Id $removeTarget.MessageId
  if ($editedWithoutImage.m -match 'attachment:[0-9a-f]{32}') {
    throw 'The removed image reference remained in the edited message.'
  }
  Assert-ImageRemoved -Id $removeTarget.AttachmentId
  Write-Host "  removed the image from message $($removeTarget.MessageId)"

  $newImageId = New-AttachmentId
  Upload-TestImage -Id $newImageId
  $newMessageId = Send-TestMessage `
    -Text "$script:RunTag-new-post`n`n![new-workflow-image.jpg](attachment:$newImageId)" `
    -Label 'New image post' -Name $script:CommunityAuthors[0]
  Write-Host "  created a new image post (message $newMessageId)"

  foreach ($post in $basePosts) {
    if ($post.MessageId -eq $removeTarget.MessageId) { continue }
    $saved = Get-TestMessage -Id $post.MessageId
    if ($saved.m -notmatch [regex]::Escape("attachment:$($post.AttachmentId)")) {
      throw "Image reference missing from base message $($post.MessageId)."
    }
  }
  Assert-ImageMatches -Id $addedImageId
  Assert-ImageMatches -Id $newImageId

  Write-Host ("PASS: {0} image posts across 2 users; {1} bounded contention posts and {2} reads; image add/remove/new-post workflow; {3} busy retries" -f `
    $PostCount, $script:ContentionPosts, $script:ContentionReads, $script:BusyRetries) -ForegroundColor Green
}
catch {
  $testFailure = $_
}
finally {
  if ($null -ne $script:SecureAdminPassword -and (Wait-ForAdminSession)) {
    try {
      $messages = @(Get-Messages)
      $runMessages = @($messages | Where-Object {
        $_.m -like "*$script:RunTag*"
      })
      foreach ($message in $runMessages) {
        if ($script:CreatedMessageIds -notcontains [uint32]$message.i) {
          $script:CreatedMessageIds.Add([uint32]$message.i)
        }
      }
    }
    catch {
      $cleanupFailures.Add("Could not discover all temporary test messages: $($_.Exception.Message)")
    }
    foreach ($messageId in @($script:CreatedMessageIds.ToArray() | Select-Object -Unique)) {
      try {
        Remove-TestMessage -Id ([uint32]$messageId)
      }
      catch {
        $cleanupFailures.Add("Could not remove temporary test message ${messageId}: $($_.Exception.Message)")
      }
    }
    try {
      Remove-StagedTestAttachments
    }
    catch {
      $cleanupFailures.Add("Could not clean all temporary staged attachments: $($_.Exception.Message)")
    }
    foreach ($attachmentId in $script:AttachmentIds) {
      try {
        Assert-ImageRemoved -Id $attachmentId
      }
      catch {
        $cleanupFailures.Add("Could not remove test attachment ${attachmentId}: $($_.Exception.Message)")
      }
    }
    try {
      $remaining = @(Get-Messages | Where-Object {
        $_.m -like "*$script:RunTag*"
      })
      if ($remaining.Count -gt 0) {
        $left = ($remaining | ForEach-Object { [string]$_.i }) -join ', '
        $cleanupFailures.Add("Temporary test messages remain on the board (IDs: $left).")
      }
      $logout = Invoke-Api -Method POST -Path '/admin/logout'
      if ($logout.StatusCode -ne 200) {
        $cleanupFailures.Add("Admin logout returned HTTP $($logout.StatusCode).")
      }
    }
    catch {
      $cleanupFailures.Add("Could not verify test cleanup or end the admin session: $($_.Exception.Message)")
    }
  }
  if ($null -ne $script:SecureAdminPassword) {
    $script:SecureAdminPassword.Dispose()
  }
  if ($null -ne $script:ContentionWriterClient) {
    $script:ContentionWriterClient.Dispose()
  }
  if ($null -ne $script:ContentionReaderClient) {
    $script:ContentionReaderClient.Dispose()
  }
  $script:Client.Dispose()
}

if ($null -ne $testFailure) {
  $cleanupFailures.Insert(0, "Attachment workflow test failed: $($testFailure.Exception.Message)")
}
if ($cleanupFailures.Count -gt 0) {
  throw ($cleanupFailures -join [Environment]::NewLine)
}
