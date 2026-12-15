# Run from PowerShell. Preview renders locally without opening a serial port.
param(
  [string]$Port,
  [ValidateNotNullOrEmpty()][string]$Message="你好呀！`n这是一张小纸条。",
  [ValidateRange(0,3600)][int]$Seconds=0,
  [switch]$Status,
  [switch]$Preview
)
$ErrorActionPreference='Stop'
if ($Preview -and $Status) { throw 'Choose either -Preview or -Status.' }
if (!$Preview -and !$Port) { throw 'Specify -Port COM3 (use your own port).' }
if (!$Status) {
  $mode=if ($Preview) {"preview"} else {"send"}
  $payload = & node "$PSScriptRoot/frame.mjs" $mode $Message $Seconds
  if ($LASTEXITCODE -ne 0) { throw 'Rendering failed.' }
  if ($Preview) { Write-Output $payload[2]; Write-Output $payload[3]; return }
}
$portHandle=[IO.Ports.SerialPort]::new($Port,115200)
$portHandle.ReadTimeout=6000
$portHandle.WriteTimeout=4000
$portHandle.DtrEnable=$true

function Send-NoteCommand([string]$line) {
  $portHandle.WriteLine($line)
  for($j=0;$j -lt 50;$j++){
    $reply=$portHandle.ReadLine().Trim()
    if($reply.StartsWith('XU:')){return $reply}
  }
  throw 'No reply from XU_USB.'
}

try {
  $portHandle.Open()
  Start-Sleep -Milliseconds 400
  $portHandle.DiscardInBuffer()
  $res=Send-NoteCommand 'XU:STATUS'
  if ($res -notmatch '^XU:ACTIVE=') { throw 'Check firmware and port.' }
  $res
  if ($Status) {return}
  if ((Send-NoteCommand 'XU?') -ne 'XU:READY') {throw 'Not ready.'}
  $data=$payload[1]
  for($i=0;$i -lt $data.Length;$i+=128){
    $chunk=$data.Substring($i,[Math]::Min(128,$data.Length-$i))
    $expected='XU:'+(($i+$chunk.Length)/2)
    if((Send-NoteCommand ('D:'+$chunk)) -ne $expected){throw "Transfer failed at $i"}
  }
  $result=Send-NoteCommand ('END:'+$payload[0])
  if ($result -ne 'XU:DISPLAY=505') {throw "Device rejected message: $result"}
  $result
} finally {$portHandle.Dispose()}

