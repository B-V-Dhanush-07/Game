extends Node2D

var clock := 0.0
var look := 0.0
var jump_sound := AudioStreamPlayer.new()
var clear_sound := AudioStreamPlayer.new()
var retry_sound := AudioStreamPlayer.new()

func _ready() -> void:
	z_index = -1
	_prepare(jump_sound, 360, 590, 0.12)
	_prepare(clear_sound, 490, 760, 0.32)
	_prepare(retry_sound, 220, 105, 0.23)

func _prepare(player: AudioStreamPlayer, start: float, finish: float, duration: float) -> void:
	const RATE := 16000
	var frames := int(RATE * duration)
	var bytes := PackedByteArray()
	bytes.resize(frames * 2)
	var phase := 0.0
	for i in frames:
		var progress := float(i) / frames
		phase += TAU * lerpf(start, finish, progress) / RATE
		var envelope := minf(progress * 18, 1) * pow(1 - progress, 2)
		bytes.encode_s16(i * 2, int(sin(phase) * envelope * 7600))
	var wave := AudioStreamWAV.new()
	wave.format = AudioStreamWAV.FORMAT_16_BITS
	wave.mix_rate = RATE
	wave.data = bytes
	player.stream = wave
	add_child(player)

func tick(delta: float, x: float) -> void:
	clock += delta
	look = lerpf(look, x, minf(delta * 3, 1))
	queue_redraw()

func _draw() -> void:
	draw_rect(Rect2(0, 0, 1152, 648), Color("#142a39"))
	draw_circle(Vector2(866 - look * 0.03, 175), 78, Color("#d9bd97"), true, -1, true)
	for layer in range(3):
		var peaks := PackedVector2Array([Vector2(-40, 648)])
		for i in range(16):
			var x := i * 94.0 - 80 - fposmod(look * (0.05 + layer * 0.13), 94)
			var y := 298 + layer * 48 + sin(i * 2.37 + layer) * (90 - layer * 17)
			peaks.append(Vector2(x, y))
		peaks.append(Vector2(1340, 648))
		draw_colored_polygon(peaks, [Color("#294550"), Color("#223f47"), Color("#1a343b")][layer])
	for i in range(17):
		var x := fposmod(i * 79.0 - look * 0.26, 1250) - 55
		var height := 117 + 31 * sin(i * 2.8)
		var root := Vector2(x, 520)
		var crown := root - Vector2(13 + sin(clock * 0.75 + i) * 4, height)
		draw_line(root, crown, Color("#122d34"), 7, true)
		draw_line(crown + Vector2(-22, 18), crown + Vector2(21, 4), Color("#122d34"), 5, true)
	for i in range(24):
		var mote := Vector2(fposmod(93 * i + clock * (8 + i % 4), 1152), 180 + i * 14 + sin(clock + i) * 12)
		draw_circle(mote, 1.2, Color(0.85, 0.9, 0.78, 0.37))
