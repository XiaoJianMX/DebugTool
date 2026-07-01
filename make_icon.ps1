# =============================================================
# make_icon.ps1
# 把 icons/debug_tool.png 转换为多尺寸 icons/debug_tool.ico
# 供 app.rc 引用，避免 windres 拒绝 PNG 资源。
#
# 用法(在 PowerShell 中):
#   cd D:\QtProject\DebugAssistant
#   .\make_icon.ps1
#
# 要求:
#   - PowerShell 5+ (Windows 10 默认)
#   - .NET Framework (System.Drawing 内置)
#
# 输出:
#   - icons\debug_tool.ico (16/32/48/256 四种尺寸，PNG 编码)
#     整个文件再也不会被 windres 拒绝。
# =============================================================

param(
    [string]$SourcePng = (Join-Path $PSScriptRoot "icons\debug_tool.png"),
    [int[]]$Sizes = @(16, 32, 48, 256)
)

if (-not (Test-Path $SourcePng)) {
    Write-Error "源 PNG 不存在: $SourcePng"
    exit 1
}

Add-Type -AssemblyName System.Drawing

# 1) 加载源 PNG
$src = [System.Drawing.Image]::FromFile((Resolve-Path $SourcePng).Path)

# 2) 为每个目标尺寸生成一张高保真缩放后的 PNG (byte[])
$iconEntries = New-Object System.Collections.Generic.List[object]
foreach ($size in $Sizes) {
    $bmp = New-Object System.Drawing.Bitmap($size, $size, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $g.SmoothingMode    = [System.Drawing.Drawing2D.SmoothingMode]::HighQuality
    $g.PixelOffsetMode  = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
    $g.Clear([System.Drawing.Color]::Transparent)
    $g.DrawImage($src, 0, 0, $size, $size)
    $g.Dispose()

    # 把每张缩放后的位图按 PNG 编码存到内存
    $ms = New-Object System.IO.MemoryStream
    $bmp.Save($ms, [System.Drawing.Imaging.ImageFormat]::Png)
    $pngBytes = $ms.ToArray()
    $ms.Dispose()
    $bmp.Dispose()

    # ICO 头要求 width/height 字段：
    #  0     表示 256
    #  16/32/48 直接写数值
    $w = if ($size -ge 256) { 0 } else { $size }
    $h = if ($size -ge 256) { 0 } else { $size }

    $iconEntries.Add([pscustomobject]@{
        Width       = [byte]$w
        Height      = [byte]$h
        PngBytes    = $pngBytes
    })
}
$src.Dispose()

# 3) 手写 ICO 文件容器 (Vista+ 允许内嵌 PNG)
$outputIco = Join-Path $PSScriptRoot "icons\debug_tool.ico"
$out = New-Object System.IO.FileStream(
    $outputIco,
    [System.IO.FileMode]::Create,
    [System.IO.FileAccess]::Write)

$bw = New-Object System.IO.BinaryWriter($out)

# ICONDIR header: 6 字节
$bw.Write([uint16]0)                            # reserved
$bw.Write([uint16]1)                            # type = icon
$bw.Write([uint16]$iconEntries.Count)           # image count

# ICONDIRENTRY: 每个 16 字节
$offset = 6 + (16 * $iconEntries.Count)
foreach ($e in $iconEntries) {
    $bw.Write([byte]$e.Width)                   # width (0 = 256)
    $bw.Write([byte]$e.Height)                  # height
    $bw.Write([byte]0)                          # color count (0 表示 >256)
    $bw.Write([byte]0)                          # reserved
    $bw.Write([uint16]1)                        # color planes
    $bw.Write([uint16]32)                       # bpp
    $bw.Write([uint32]$e.PngBytes.Length)       # image data size
    $bw.Write([uint32]$offset)                  # image data offset
    $offset += $e.PngBytes.Length
}

# 4) 写图片数据 (每张 PNG 一段)
foreach ($e in $iconEntries) {
    $bw.Write($e.PngBytes)
}

$bw.Flush()
$bw.Close()
$out.Close()

Write-Host "已生成: $outputIco"
Write-Host ("  尺寸: " + (($iconEntries | ForEach-Object { "$($_.Width)x$($_.Height)" }) -join ", "))
