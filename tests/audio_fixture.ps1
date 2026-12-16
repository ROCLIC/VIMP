# ROCLIC
param([Parameter(Mandatory=$true)][string]$OutputFile)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Speech
$stream = [IO.File]::Open($OutputFile, [IO.FileMode]::CreateNew, [IO.FileAccess]::Write)
try {
    $speech = New-Object System.Speech.Synthesis.SpeechSynthesizer
    $format = New-Object System.Speech.AudioFormat.SpeechAudioFormatInfo(8000,
        [System.Speech.AudioFormat.AudioBitsPerSample]::Sixteen,
        [System.Speech.AudioFormat.AudioChannel]::Mono)
    # ROCLIC
    $speech.SetOutputToAudioStream($stream, $format)
    $speech.Speak("VIMP. Control de radio en el puerto. Uno, dos, tres. Recibido. La prueba de sonido ha terminado.")
    $speech.Voice.Name
} finally {
    if ($speech) { $speech.Dispose() }
    $stream.Dispose()
}
# ROCLIC
