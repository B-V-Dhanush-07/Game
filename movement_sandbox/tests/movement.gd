extends SceneTree

const SANDBOX = preload("res://sandbox.tscn")
var failures := 0

func _initialize() -> void:
	call_deferred("_run")

func _ticks(count: int) -> void:
	for i in count:
		await physics_frame

func _check(condition: bool, message: String) -> void:
	if not condition:
		failures += 1
		push_error(message)

func _finger(index: int, pressed: bool, position: Vector2, canceled := false) -> InputEventScreenTouch:
	var event := InputEventScreenTouch.new()
	event.index = index
	event.pressed = pressed
	event.position = position
	event.canceled = canceled
	return event

func _run() -> void:
	var sandbox = SANDBOX.instantiate()
	sandbox.profile_path = ""
	root.add_child(sandbox)
	await _ticks(30)
	var runner = sandbox.runner
	_check(runner.is_on_floor(), "Spawn needs stable ground")

	var right := sandbox._button(1).get_center() as Vector2
	var jump := sandbox._button(3).get_center() as Vector2
	sandbox._input(_finger(0, true, right))
	sandbox._input(_finger(1, true, jump))
	await _ticks(6)
	_check(runner.position.x > 125.0 and runner.velocity.y < -300.0, "Two fingers must run and jump together")
	sandbox._input(_finger(1, false, jump, true))
	await _ticks(2)
	_check(runner.velocity.y > -241.0 and sandbox.fingers.has(0), "Cancel must cut jump and retain the other finger")
	sandbox._input(_finger(2, true, jump))
	await _ticks(2)
	_check(not runner.air_jump and runner.velocity.y < -400.0, "Second jump must consume the air jump")
	sandbox._input(_finger(2, false, jump))
	sandbox._input(_finger(3, true, jump))
	await _ticks(9)
	_check(runner.jump_buffer == 0 and not runner.air_jump, "Third press must expire in the air")
	sandbox._notification(Node.NOTIFICATION_APPLICATION_FOCUS_OUT)
	await _ticks(8)
	_check(sandbox.fingers.is_empty() and absf(runner.velocity.x) < 1.0, "Focus loss must stop touch movement")
	await _ticks(40)
	_check(runner.is_on_floor() and runner.air_jump, "Stable landing must restore the second jump")

	runner.position = Vector2(550, 490)
	runner.velocity = Vector2.ZERO
	await _ticks(1)
	var dash := sandbox._button(2).get_center() as Vector2
	sandbox._input(_finger(0, true, right))
	sandbox._input(_finger(1, true, dash))
	await _ticks(8)
	_check(runner.position.x <= 577.1 and runner.dash_left == 0, "Dash must stop at the wall")
	_check(not runner.air_dash and runner.cooldown > 0, "Air dash spends charge and starts cooldown")
	await _ticks(2)
	_check(runner.sliding and runner.velocity.y <= 100.1, "Wall slide must cap fall speed")
	sandbox._input(_finger(2, true, jump))
	await _ticks(4)
	_check(runner.velocity.x < 0 and runner.steering_lock > 0, "Wall jump must push away despite held input")
	var pause := sandbox._button(4).get_center() as Vector2
	sandbox._input(_finger(3, true, pause))
	var frozen: Vector2 = runner.position
	await _ticks(4)
	_check(paused and runner.position == frozen and sandbox.fingers.is_empty(), "Pause must freeze physics and release touches")
	sandbox._input(_finger(4, true, pause))
	await _ticks(2)
	_check(not paused and runner.move_axis == 0, "Resume must not restore stale movement")

	runner.position = Vector2(940, 528)
	runner.velocity = Vector2.ZERO
	await _ticks(5)
	sandbox._input(_finger(0, true, jump))
	await _ticks(20)
	_check(runner.position.y >= 480.9, "Jump must stay below the ceiling")
	sandbox._input(_finger(0, false, jump))

	runner.position = Vector2(360, 524)
	runner.velocity = Vector2.ZERO
	await _ticks(6)
	sandbox._input(_finger(0, true, right))
	for i in range(40):
		await _ticks(1)
		if not runner.is_on_floor():
			break
	_check(not runner.is_on_floor() and runner.coyote > 0, "Walking off an edge must open a coyote window")
	sandbox._input(_finger(1, true, jump))
	await _ticks(3)
	_check(runner.velocity.y < -400 and runner.air_jump, "Coyote jump must preserve the air jump")
	sandbox._release_controls()

	runner.position = Vector2(160, 485)
	runner.velocity = Vector2(0, 400)
	await _ticks(1)
	runner.air_jump = false
	sandbox._input(_finger(1, true, jump))
	await _ticks(10)
	_check(runner.velocity.y < 0 and runner.jump_buffer == 0, "Buffered jump must fire once on landing")
	sandbox._release_controls()

	await _ticks(2)
	var key := InputEventKey.new()
	key.physical_keycode = KEY_F
	key.pressed = true
	Input.parse_input_event(key)
	await _ticks(5)
	_check(runner.velocity.x > 0, "Keyboard movement must reach the same controller")
	key = InputEventKey.new()
	key.physical_keycode = KEY_F
	Input.parse_input_event(key)
	await _ticks(8)
	_check(absf(runner.velocity.x) < 1.0, "Keyboard release must brake")

	print("Movement checks finished with %d failures" % failures)
	quit(1 if failures else 0)
