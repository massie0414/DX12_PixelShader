param(
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Debug'
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$root = Split-Path -Parent $PSScriptRoot
$exe = Join-Path $root "x64\$Configuration\PixelShader.exe"
$work = New-Item -ItemType Directory -Force -Path "$root\obj\check-$Configuration"
$log = Join-Path $work.FullName 'stderr.log'
$options = @{
    FilePath = $exe
    ArgumentList = '--capture', '--warp'
    WorkingDirectory = $work.FullName
    WindowStyle = 'Hidden'
    RedirectStandardError = $log
}
$app = Start-Process @options -Wait -PassThru
if ($app.ExitCode -ne 0) {
    throw "Capture failed (exit $($app.ExitCode)). $(Get-Content -Raw $log)"
}

$images = @{}
try {
    foreach ($name in 'color', 'texture', 'lighting', 'knot', 'edges') {
        $images[$name] = [System.Drawing.Bitmap]::new("$($work.FullName)\captures\$name.png")
    }

    # The three RGB corners contribute equally at the centroid. Linear 1/3
    # becomes about 156 in an 8-bit sRGB channel. Allow for pixel rounding.
    $color = $images.color
    $center = $color.GetPixel(272, 290)
    foreach ($channel in $center.R, $center.G, $center.B) {
        if ([Math]::Abs([int]$channel - 156) -gt 3) { throw "Unexpected centroid color $center" }
    }
    if ($color.GetPixel(272, 85).R -lt 220 -or $color.GetPixel(114, 380).B -lt 220 -or
        $color.GetPixel(430, 380).G -lt 220) { throw 'Unexpected vertex colors.' }

    $plain = $images.texture
    $lit = $images.lighting
    if ($plain.GetPixel(272, 85).R -lt 220 -or $plain.GetPixel(188, 300).G -lt 150) {
        throw 'Expected orange and turquoise texture bands.'
    }
    if ($lit.GetPixel(232, 220).R -lt $plain.GetPixel(232, 220).R + 100 -or
        $lit.GetPixel(323, 398).R -gt $plain.GetPixel(323, 398).R - 100) {
        throw 'Expected a highlight and a shaded region.'
    }

    $changed = 0
    for ($y = 0; $y -lt $images.knot.Height; $y += 8) {
        for ($x = 0; $x -lt $images.knot.Width; $x += 8) {
            if ($images.knot.GetPixel($x, $y).ToArgb() -ne $images.edges.GetPixel($x, $y).ToArgb()) {
                $changed++
            }
        }
    }
    if ($changed -lt 500) { throw 'Missing triangle edges on the knot.' }
    Write-Output "PASS ($Configuration, WARP) - interpolation, texture, lighting and mesh edges"
}
finally {
    foreach ($bitmap in $images.Values) { $bitmap.Dispose() }
}
