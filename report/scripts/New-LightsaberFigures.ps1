# Rebuild the report PNGs with Windows PowerShell and System.Drawing.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$imageFolder = Join-Path (Split-Path -Parent $PSScriptRoot) 'img'
[IO.Directory]::CreateDirectory($imageFolder) | Out-Null

$ink = '#20354C'
$muted = '#4E637A'
$line = '#A8BACB'
$blue = '#DCEBFF'    # MCU and LED
$green = '#DBF2E8'   # input sensors
$amber = '#FCEACF'   # haptic output
$purple = '#ECE3F9'  # audio
$neutral = '#F0F4F8'

function Brush($color) {
    [Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml($color))
}

function Label($x, $y, $value, $size = 17, $color = $ink, [switch]$Bold) {
    $style = if ($Bold) { [Drawing.FontStyle]::Bold } else { [Drawing.FontStyle]::Regular }
    $font = [Drawing.Font]::new('Segoe UI', $size, $style, [Drawing.GraphicsUnit]::Pixel)
    $brush = Brush $color
    try { $g.DrawString($value, $font, $brush, [single]$x, [single]$y) }
    finally { $font.Dispose(); $brush.Dispose() }
}

function Rect($x, $y, $w, $h, $fill, $stroke = $line) {
    $brush = Brush $fill
    $pen = [Drawing.Pen]::new([Drawing.ColorTranslator]::FromHtml($stroke), 1.5)
    try {
        $g.FillRectangle($brush, [single]$x, [single]$y, [single]$w, [single]$h)
        $g.DrawRectangle($pen, [single]$x, [single]$y, [single]$w, [single]$h)
    } finally { $brush.Dispose(); $pen.Dispose() }
}

function Oval($x, $y, $w, $h, $fill, $stroke = $line) {
    $brush = Brush $fill
    $pen = [Drawing.Pen]::new([Drawing.ColorTranslator]::FromHtml($stroke), 1.5)
    try {
        $g.FillEllipse($brush, [single]$x, [single]$y, [single]$w, [single]$h)
        $g.DrawEllipse($pen, [single]$x, [single]$y, [single]$w, [single]$h)
    } finally { $brush.Dispose(); $pen.Dispose() }
}

function Wire($x1, $y1, $x2, $y2, $color = $ink, [switch]$Dash, [switch]$Arrow, [switch]$Both) {
    $pen = [Drawing.Pen]::new([Drawing.ColorTranslator]::FromHtml($color), 1.8)
    if ($Dash) { $pen.DashStyle = [Drawing.Drawing2D.DashStyle]::Dash }
    $cap = [Drawing.Drawing2D.AdjustableArrowCap]::new(4, 5)
    if ($Arrow -or $Both) { $pen.CustomEndCap = $cap }
    if ($Both) { $pen.CustomStartCap = $cap }
    try { $g.DrawLine($pen, [single]$x1, [single]$y1, [single]$x2, [single]$y2) }
    finally { $pen.Dispose(); $cap.Dispose() }
}

function Box($x, $y, $w, $h, $title, $body = '', $fill = $neutral) {
    Rect $x $y $w $h $fill
    Label ($x+11) ($y+7) $title 18 $ink -Bold
    if ($body) { Label ($x+11) ($y+32) $body 15 $muted }
}

function Dimension($x1, $y1, $x2, $y2, $tx, $ty, $value) {
    Wire $x1 $y1 $x2 $y2 $muted -Both
    Label $tx $ty $value 16 $muted
}

function Figure($file, $title, $subtitle, $draw, $height = 600) {
    $bitmap = [Drawing.Bitmap]::new(2200, 2 * $height)
    $bitmap.SetResolution(300, 300)
    $g = [Drawing.Graphics]::FromImage($bitmap)
    try {
        $g.Clear([Drawing.Color]::White)
        $g.ScaleTransform(2, 2)
        $g.SmoothingMode = [Drawing.Drawing2D.SmoothingMode]::AntiAlias
        $g.TextRenderingHint = [Drawing.Text.TextRenderingHint]::AntiAliasGridFit
        Label 38 23 $title 32 $ink -Bold
        Label 40 67 $subtitle 16 $muted
        Wire 40 101 1060 101 $line
        & $draw
        $bitmap.Save((Join-Path $imageFolder $file), [Drawing.Imaging.ImageFormat]::Png)
    } finally { $g.Dispose(); $bitmap.Dispose() }
}

Figure '01_project_overview.png' 'Interactive Lightsaber with Virtual Opponent' 'Non-contact motion game | System concept' {
    Box 45 135 245 80 'Jelly sample' 'Surface color input' $green
    Box 405 135 245 80 'MCU 2 / Game controller' 'TCS34725 color + round control' $blue
    Box 770 135 280 80 'Virtual opponent on PC' 'Direction cue and live score'
    Wire 290 175 405 175 -Arrow
    Wire 650 175 770 175 -Both
    Wire 527 215 527 272 -Both
    Label 549 227 'RGB, round command and result' 15 $muted
    Box 45 272 290 90 'User input' "Grip with FSR 402`nMove in the indicated direction" $green
    Box 405 272 645 90 'Lightsaber and external MCU 1' "IMU motion detection  |  Color LED  |  Haptic cue  |  Hilt audio" $blue
    Wire 335 317 405 317 -Arrow
    Rect 240 425 170 31 $neutral
    Rect 410 430 445 21 $blue
    Oval 844 430 21 21 $blue
    Label 244 465 'Hilt with DFPlayer and speaker' 16
    Label 595 465 'Dual-sided light blade' 16
    Label 252 525 'Fallback RGB (0, 0, 255)  |  Six rounds  |  Both MCU boards outside the prop' 19 $ink -Bold
}

Figure '02_system_architecture.png' 'System architecture' 'MCU roles and data flow | Wireless module and PC interface TBD' {
    Box 45 160 250 145 'MCU 1 / Lightsaber' "FSR, IMU and button input`nDirection detection`nLED, haptic and audio output`nExternal board" $blue
    Box 425 160 250 145 'MCU 2 / Game' "Color classification`nDirection and round control`nScore and display events`nExternal board" $blue
    Box 805 160 245 145 'PC / Display' "Virtual opponent`nDirection cue and score`nStart input candidate"
    Wire 295 207 425 207 -Arrow
    Wire 425 253 295 253 -Arrow
    Label 300 183 'Round result' 15
    Label 303 257 'RGB / round' 15
    Wire 675 225 805 225 -Both -Dash
    Label 683 197 'PC link TBD' 15
    Box 425 390 250 75 'KS0407 / Jelly station' 'I2C RGBC measurement' $green
    Wire 550 390 550 305 -Both
    Box 45 390 250 102 'Hilt and blade' "Sensors and actuators`nExternal cable routing TBD" $neutral
    Wire 170 305 170 390 -Both
    Label 302 325 'Wireless link' 16 $muted
    Label 45 536 'Game ID + round ID associate commands with results. Link and protocol are preliminary.' 17 $muted
}

Figure '03_lightsaber_dimension.png' 'Overall dimensions' 'Mechanical Revision 0.2 | mm | Side view, radial scale enlarged' {
    # The longitudinal scale is shared by every length, including insertion.
    $left = 70
    $scale = 0.8
    $joint = $left + 250 * $scale
    $start = $joint - 40 * $scale
    $right = $left + 1170 * $scale
    Rect $left 275 ($joint-$left) 70 $neutral $ink
    Rect $joint 283 ($right-$joint) 54 $blue $ink
    Rect $start 283 ($joint-$start) 54 $blue $ink
    Wire $joint 155 $joint 480 $muted -Dash
    Wire $start 265 $start 402 $muted -Dash
    Wire $left 177 $left 275 $line
    Wire $right 177 $right 283 $line
    Dimension $left 177 $right 177 495 145 'Overall 1170'
    Dimension $left 237 $joint 237 104 208 'Hilt 250'
    Dimension $joint 237 $right 237 540 208 'Blade exposed 920'
    Dimension $start 389 $joint 389 77 375 'Insertion 40'
    Wire 174 389 $start 389 $muted
    Wire $start 403 $start 462 $line
    Wire $right 337 $right 462 $line
    Dimension $start 461 $right 461 540 425 'Blade total 960'
    Label 75 506 'Hilt base: OD 38 / ID 32 / wall 3' 17
    Label 540 506 'Blade: OD 30 / ID 26 / wall 2' 17
    Label 75 540 'Hilt upper datum at blade interface. FSR protrusion excluded from base OD.' 16 $muted
}

Figure '04_hilt_internal_layout.png' 'Hilt internal layout' 'Mechanical Revision 0.2 | Axial positions in mm from hilt top' {
    $zones = @(
        @(0,40,'Blade','40',$blue),
        @(40,75,'MPU6050','35',$green),
        @(75,155,'Grip / FSR / button','80',$green),
        @(155,180,'Motor','25',$amber),
        @(180,215,'DFPlayer','35',$purple),
        @(215,230,'Wire','15',$neutral),
        @(230,250,'SPK','20',$purple)
    )
    foreach ($zone in $zones) {
        $x = 55 + 3.9 * $zone[0]
        $width = 3.9 * ($zone[1] - $zone[0])
        Rect $x 248 $width 94 $zone[4] $ink
        Label ($x+5) 272 $zone[2] 16 $ink -Bold
        Label ($x+5) 307 $zone[3] 15 $muted
        Wire $x 343 $x 362 $line
        Label ($x-9) 366 ($zone[0].ToString()) 15
    }
    Wire 1030 343 1030 362 $line
    Label 1016 366 '250' 15
    $imu = 55 + 3.9*55
    $motor = 55 + 3.9*165
    Wire $imu 159 $imu 247 $muted -Dash
    Wire $motor 159 $motor 247 $muted -Dash
    Dimension $imu 165 $motor 165 379 129 '110 mm center spacing'
    Label ($imu-41) 209 'Center 55' 16
    Label ($motor-47) 209 'Center 165' 16
    Wire 55 417 1028 417 $muted -Arrow
    Label 55 434 'Top (0)' 16
    Label 862 434 'Bottom / sound vent' 16
    Label 55 482 'DFPlayer and speaker are inside the hilt. Allow access to MicroSD and speaker connector.' 17
    Label 55 518 'Wire = assembly clearance. SPK = COM-21311, OD 28; thickness and mounting stack TBD.' 16 $muted
    Label 55 546 'A second actuator is proposed. Its mounting position is TBD.' 16 $muted
}

Figure '05_fsr_mounting.png' 'FSR mounting surface' 'Mechanical Revision 0.2 | mm | Top view and transverse section A-A' {
    Label 65 126 'Top view' 20 $ink -Bold
    Rect 75 242 505 146 $neutral
    Rect 204 268 242 94 $green $ink
    Oval 225 286 56 56 '#9AD4B9' $ink
    Rect 281 307 141 15 '#9AD4B9' $ink
    Wire 204 224 204 268 $line
    Wire 446 224 446 268 $line
    Dimension 204 224 446 224 249 188 '65'
    Dimension 470 268 470 362 479 305 '22'
    Wire 171 268 204 268 $line
    Wire 171 362 204 362 $line
    Wire 333 243 333 389 $muted -Dash
    Label 324 219 'A' 16
    Label 324 391 'A' 16
    Label 75 423 'Axial position 90 to 155 from hilt top' 17
    Label 75 455 'Tail and connector routing TBD' 16 $muted
    Label 650 126 'Section A-A' 20 $ink -Bold
    # 5 drawing units per mm, top of base cylinder at y=245.
    Oval 738 245 190 190 $neutral $ink
    $pad = [Drawing.Drawing2D.GraphicsPath]::new()
    $padBrush = Brush $green
    $padPen = [Drawing.Pen]::new([Drawing.ColorTranslator]::FromHtml($ink), 1.5)
    try {
        $pad.AddLine(778, 240, 888, 240)
        $pad.AddBezier(888, 240, 899, 241, 902, 265, 912, 287)
        $pad.AddArc(738, 245, 190, 190, -34, -112)
        $pad.AddBezier(754, 287, 764, 265, 767, 241, 778, 240)
        $pad.CloseFigure()
        $g.FillPath($padBrush, $pad)
        $g.DrawLine($padPen, 778, 240, 888, 240)
        $g.DrawBezier($padPen, 888, 240, 899, 241, 902, 265, 912, 287)
        $g.DrawBezier($padPen, 754, 287, 764, 265, 767, 241, 778, 240)
    } finally { $pad.Dispose(); $padBrush.Dispose(); $padPen.Dispose() }
    Oval 753 260 160 160 '#FFFFFF' $ink
    Wire 778 240 888 240 $ink
    Wire 715 245 948 245 $muted -Dash
    Wire 835 225 835 440 $line -Dash
    Wire 888 240 950 204 $muted
    Label 916 170 "Flat width 22`nCenter rise 1" 16
    Dimension 738 351 928 351 787 357 'Base OD 38'
    Dimension 753 390 913 390 812 393 'ID 32'
    Label 710 461 'Base wall 3 | Add material outside the cylinder.' 16
    Label 65 532 'Blend the outer edges and verify zero-load FSR output after assembly.' 18 $muted
}

Figure '06_blade_cross_section.png' 'Dual-sided blade lighting' 'Mechanical Revision 0.2 | mm | Section shown with nominal component dimensions' {
    $cx = 330
    $cy = 340
    Oval ($cx-165) ($cy-165) 330 330 $neutral $ink
    Oval ($cx-143) ($cy-143) 286 286 '#FFFFFF' $ink
    Rect ($cx-77) ($cy-11) 154 22 $neutral $ink
    Rect ($cx-70.4) ($cy-55) 140.8 44 $blue $ink
    Rect ($cx-70.4) ($cy+11) 140.8 44 $blue $ink
    Wire $cx 280 $cx 228 '#316FBE' -Arrow
    Wire $cx 400 $cx 453 '#316FBE' -Arrow
    Wire 400 299 550 239 $muted
    Wire 407 340 550 340 $muted
    Wire 400 383 550 435 $muted
    Label 563 214 "Upper LED strip`nWidth 12.8 / thickness 4 / target length 900" 18
    Label 563 313 "Support`nWidth 14 / thickness 2 / nominal stack 10" 18
    Label 563 410 "Lower LED strip`nWidth 12.8 / thickness 4 / target length 900" 18
    Label 556 505 'Tube OD 30 / ID 26 / wall 2' 18 $ink -Bold
    Label 556 537 'Diffuser, adhesive and lead clearance TBD.' 16 $muted
}

Figure '07_mcu1_circuit.png' 'MCU 1 circuit connections' 'Signal-level design | Supply sizing, harness, connector and level checks pending' {
    Rect 38 127 218 549 $blue $ink
    Label 53 138 'NUCLEO-F411RE' 21 $ink -Bold
    $rows = @(
        @(188, 'PA0 / ADC1_IN0','FSR 402 divider','3.3 V - FSR - PA0 - R (TBD) - GND',$green),
        @(248, 'PB8 SCL / PB9 SDA','MPU6050','SCL / SDA, 3.3 V pull-ups; VCC and AD0 verify',$green),
        @(308, 'PB6 / TIM4_CH1','DRV8833','AIN1 PWM, AIN2 Low candidate; VM / nSLEEP TBD',$amber),
        @(368, 'PC7 / EXTI7','Push button','Contact to GND, pull-up and falling edge candidate',$green),
        @(428, 'PB5 / TIM3_CH2','Two NEX LED strips','Data format, topology, level conversion and rail TBD',$blue),
        @(488, 'PA11 TX / PA12 RX','DFPlayer Mini','TX -> RX / RX <- TX; 5 V candidate; BUSY TBD',$purple),
        @(548, 'Interface / pins TBD','Wireless endpoint','Existing module, signal level, power and wiring TBD',$neutral),
        @(608, 'PB7 / TIM4_CH2','DRV8833 B channel candidate','BIN1 PWM, BIN2 Low; confirm module and shared VM',$amber)
    )
    foreach ($row in $rows) {
        $y = $row[0]
        Label 51 ($y+11) $row[1] 16
        Wire 256 ($y+23) 375 ($y+23) $ink -Dash
        Box 375 $y 460 53 $row[2] $row[3] $row[4]
    }
    Wire 835 331 875 331 -Arrow
    Box 875 308 184 53 'PN-VM102' 'Across AOUT1 / AOUT2' $amber
    Wire 835 511 875 511 -Arrow
    Box 875 488 184 53 'COM-21311' 'Across SPK1 / SPK2' $purple
    Wire 835 631 875 631 -Arrow
    Box 875 608 184 53 'Second motor TBD' 'Across BOUT1 / BOUT2' $amber
    Label 41 696 'Common signal GND. Speaker leads connect across DFPlayer outputs. Power paths and protection TBD.' 17 $muted
} 733

Figure '08_mcu2_circuit.png' 'MCU 2 circuit connections' 'Signal-level design | PC and wireless interfaces remain candidates' {
    Rect 40 150 255 352 $blue $ink
    Label 56 161 'NUCLEO-F411RE' 22 $ink -Bold
    Label 56 235 "PB8 / I2C1 SCL`nPB9 / I2C1 SDA`n3.3 V and signal GND" 16
    Wire 295 242 540 242 -Both
    Wire 295 262 540 262 -Both
    Label 320 204 'Open drain, AF4' 16
    Label 320 267 '3.3 V pull-ups, verify module' 15
    Box 540 210 511 84 'TCS34725 / KS0407' "SCL / SDA, VCC candidate 3.3 V, common GND`nConfirm pull-ups, logic levels and address 0x29" $green
    Label 56 337 "PA9 TX / PA10 RX`nUSART1 AF7 candidate" 16
    Wire 295 352 540 352 -Both -Dash
    Label 319 326 'TX/RX cross, GND' 16
    Box 540 318 511 72 'Wireless endpoint TBD' 'Module pinout, supply, baud and framing TBD'
    Label 56 444 "PA2 TX / PA3 RX`nUSART2 AF7 candidate" 16
    Wire 295 456 540 456 -Both -Dash
    Label 319 429 'Board bridge check' 16
    Box 540 422 511 72 'ST-LINK VCP to PC' 'Connector route, serial settings and protocol TBD'
    Label 42 539 'PB8/PB9 are local to MCU 2. MCU 1 uses a separate I2C bus.' 17 $muted
}

Figure '09_state_diagram.png' 'System state diagram' 'Initial FSM proposal | Detailed guard conditions are in the transition table' {
    $top = @('OFF','COLOR_SELECTION','IGNITION','IDLE','GAME_READY')
    $xPositions = @(40, 246, 452, 658, 864)
    for ($i=0; $i -lt $top.Count; $i++) {
        $x = $xPositions[$i]
        Box $x 155 184 48 $top[$i] '' $blue
        if ($i -gt 0) { Wire ($x-22) 179 $x 179 -Arrow }
    }
    Label 247 126 'Color valid or timeout' 15
    Label 654 126 'Start + grip + link' 15
    Wire 955 203 955 278 -Arrow
    Box 864 278 184 50 'ATTACK_EVENT' '' $blue
    Wire 864 303 787 303 -Arrow
    Box 549 278 238 50 'MOTION_DETECTION' '' $green
    Wire 549 302 475 266 -Arrow
    Wire 549 307 475 355 -Arrow
    Box 300 241 175 48 'SUCCESS' '' $green
    Box 300 332 175 48 'FAIL' '' $amber
    Wire 300 265 259 265
    Wire 300 355 259 355
    Wire 259 265 259 416
    Wire 259 416 955 416
    Wire 955 416 955 328 -Arrow
    Label 612 385 'Next round after slot end' 15
    Wire 259 416 259 489
    Wire 259 489 310 489 -Arrow
    Label 44 467 'All six rounds complete' 16
    Box 310 465 185 48 'GAME_RESULT' '' $blue
    Wire 495 489 597 489 -Arrow
    Box 597 465 175 48 'SHUTDOWN' '' $neutral
    Wire 772 489 881 489 -Arrow
    Box 881 465 167 48 'OFF' '' $neutral
    Label 43 554 'Stop request or link-loss policy can also lead from active states to SHUTDOWN.' 16 $muted
}

Figure '10_game_flowchart.png' 'Six-round game flow' 'Initial algorithm | MCU 2 schedules rounds and owns the score' {
    Box 50 133 265 64 'Read jelly color' 'MCU 2 / KS0407 RGBC' $green
    Box 409 133 263 64 'Check color validity' 'Repeat quality and color test' $green
    Wire 315 164 409 164 -Arrow
    Box 785 123 260 63 'Apply recognized RGB' 'Color valid' $blue
    Box 785 202 260 63 'Apply RGB (0, 0, 255)' 'Invalid or color timeout' $blue
    Wire 672 155 785 155 -Arrow
    Wire 672 173 785 232 -Arrow
    Wire 1045 154 1064 154
    Wire 1045 233 1064 233
    Wire 1064 154 1064 300
    Wire 1064 300 1045 300 -Arrow
    Box 785 275 260 53 'Ignition and game start' '' $blue
    Wire 915 328 915 374 -Arrow
    Box 785 374 260 67 'Show direction and cue' 'Virtual opponent + motor' $amber
    Wire 785 407 672 407 -Arrow
    Box 409 374 263 67 'Sample IMU for up to 1 s' 'Compare motion and direction' $green
    Wire 409 407 315 407 -Arrow
    Box 50 374 265 67 'Record result and effects' 'Success +1, failure +0' $purple
    Wire 182 441 182 480 -Arrow
    Box 50 480 265 68 'End of 5 s slot' 'Check round count' $neutral
    Wire 315 514 620 514 -Arrow
    Box 620 483 425 65 'After round 6, display result' 'Win if score >= 4; play result sound, then shut down' $purple
    Wire 182 548 182 573
    Wire 182 573 1064 573
    Wire 1064 573 1064 425
    Wire 1064 425 1045 425 -Arrow
    Label 460 575 'More rounds: repeat from the direction cue' 15
} 626

Figure '11_vibration_interference.png' 'Vibration transmission paths' 'Concept diagram | Nominal axial positions, no measured transfer data' {
    Rect 58 190 974 120 $neutral $ink
    $imu = 58 + 974 * 55 / 250
    $motor = 58 + 974 * 165 / 250
    Dimension $imu 153 $motor 153 401 117 '110 mm separation target'
    Wire $imu 154 $imu 216 $muted -Dash
    Wire $motor 154 $motor 216 $muted -Dash
    Box ($imu-75) 222 150 64 'MPU6050' 'Axial center 55' $green
    Box ($motor-78) 222 156 64 'PN-VM102' 'Axial center 165' $amber
    Box 865 222 154 64 'Speaker' 'Zone 230-250' $purple
    Wire ($motor-78) 252 ($imu+75) 252 '#A56420' -Dash -Arrow
    Wire 941 286 941 339 '#674F96' -Dash
    Wire 941 339 $imu 339 '#674F96' -Dash
    Wire $imu 339 $imu 286 '#674F96' -Dash -Arrow
    Label 473 345 'Housing / mount transmission path' 16 $muted
    Box 58 410 304 89 'Mechanical measures' "Rigid IMU fixture and axis alignment`nCompare mounts on assembled hilt" $green
    Box 396 410 304 89 'Control measures' "Reduce PWM duty during detection`nMaintain rotation, then restore duty" $amber
    Box 734 410 298 89 'Experimental measures' "Compare motor and speaker runs`nRMS, FFT, detection and false alarms" $purple
}

Figure '12_digital_lpf.png' 'Digital low-pass filtering' 'Signal-processing concept | Filter bandwidth and cut-off to be determined from test data' {
    Box 48 160 208 86 'MPU6050 axes' "Accelerometer`nGyroscope" $green
    Box 303 160 208 86 'Internal DLPF' "CONFIG / DLPF_CFG`nBandwidth and delay" $green
    Box 558 160 208 86 'Sample and transfer' "SMPLRT_DIV / I2C`nMeasure sample cadence" $blue
    Box 813 160 238 86 'STM32 software LPF' "First-order recursion`nTune per measured spectrum" $blue
    Wire 256 203 303 203 -Arrow
    Wire 511 203 558 203 -Arrow
    Wire 766 203 813 203 -Arrow
    Wire 932 246 932 332 -Arrow
    Box 813 332 238 79 'Direction classifier' 'Compare accuracy and latency' $green
    Box 48 321 695 137 'Filter update for each measured axis' "y[k] = alpha * y[k-1] + (1 - alpha) * x[k]`ntau = 1 / (2 * pi * fc)`nalpha = exp(-Ts / tau)" $neutral
    Label 48 510 'Evaluate aliasing before downsampling and compare filtered/unfiltered direction decisions.' 17 $muted
}

Figure '13_sound_system.png' 'Internal sound system' 'Differential speaker connection | Single-track playback' {
    Box 40 166 234 95 'STM32 / outside hilt' "USART6 PA11 TX / PA12 RX`n9600 baud, 8N1 candidate" $blue
    Rect 365 132 690 184 '#FBF9FF' $line
    Label 378 136 'Inside hilt' 16 $muted -Bold
    Box 408 174 222 96 'DFPlayer Mini' "UART RX/TX, MicroSD`nPower and BUSY TBD" $purple
    Box 827 174 195 96 'COM-21311' "4 ohm, 2.5 W, OD 28`nBottom sound vent" $purple
    Wire 274 211 408 211 -Both
    Label 280 184 'UART crossed' 15
    Wire 630 204 827 204
    Wire 630 241 827 241
    Label 694 179 'SPK1' 15
    Label 694 244 'SPK2' 15
    Box 40 392 234 79 'Ignition' 'Play once, then start hum' $purple
    Box 337 392 192 79 'Hum' 'Single-track loop' $purple
    Box 590 392 225 79 'Round effect' 'Success or fail sound' $purple
    Box 870 392 185 79 'Result / shutdown' 'One-shot sounds' $purple
    Wire 274 431 337 431 -Arrow
    Wire 529 431 590 431 -Arrow
    Wire 815 431 870 431 -Arrow
    Wire 700 471 700 510
    Wire 700 510 433 510
    Wire 433 510 433 471 -Arrow
    Label 477 519 'Return to hum between rounds' 16 $muted
}

Figure '14_timing_diagram.png' 'Game and round timing' 'Initial timing proposal | Conceptual schedule, no measured data' {
    for ($i=0; $i -lt 6; $i++) {
        $x = 56 + 165 * $i
        Box $x 133 165 56 ('Round ' + ($i+1)) '5 s slot' $blue
        Label ($x-4) 195 (($i*5).ToString() + ' s') 15
    }
    Label 1017 195 '30 s' 15
    Label 56 232 "One round enlarged`nSchematic phase widths" 16 $ink -Bold
    $axisStart = 265
    $axisEnd = 1020
    Wire $axisStart 517 $axisEnd 517 -Arrow
    Label 249 523 '0 s' 16
    Label 1000 523 '5 s' 16
    Label 56 291 'Round event' 17
    Label 56 355 'Motor duty' 17
    Label 56 436 'IMU schedule' 17
    Box 265 272 148 53 'Attack cue' '' $amber
    Box 413 272 208 53 'Respond / detect' '' $green
    Box 621 272 178 53 'Feedback' '' $purple
    Box 799 272 221 53 'Slot remainder' '' $neutral
    Dimension 413 260 621 260 481 232 '1 s window'
    Wire 265 393 1020 393 $line
    Wire 265 347 413 347 '#A56420'
    Wire 413 347 413 373 '#A56420'
    Wire 413 373 621 373 '#A56420'
    Wire 621 373 621 347 '#A56420'
    Wire 621 347 799 347 '#A56420'
    Wire 799 347 799 393 '#A56420'
    Label 295 350 'Normal' 15
    Label 446 350 'Reduced, > 0' 15
    Label 645 350 'Restore normal' 15
    for ($x=413; $x -le 621; $x+=16) { Wire $x 429 $x 457 '#377B65' }
    Label 414 466 '10 ms sampling; pulses illustrative' 16
    Label 689 441 'Scheduler interrupt: 1 ms' 16
}
