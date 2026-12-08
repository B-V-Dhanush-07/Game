extends Node2D

const PROGRESS = preload("res://progress.gd")
const FOREST = preload("res://forest.gd")
const COURSE = preload("res://course.gd")
const DUEL = preload("res://duel.gd")
const RUNNER = preload("res://runner.tscn")
const SPAWN := Vector2(125, 510)
const TERRAIN := [
	Rect2(0, 555, 392, 93), Rect2(508, 555, 644, 93),
	Rect2(590, 424, 36, 131), Rect2(720, 365, 36, 190),
	Rect2(872, 432, 185, 23), Rect2(1080, 220, 40, 335),
]
const BUTTONS := [&"left", &"right", &"dash", &"jump", &"pause", &"course", &"combat", &"throw", &"blade", &"element", &"reset", &"charm", &"skill"]
const LABELS := ["LEFT", "RIGHT", "DASH", "JUMP", "PAUSE", "COURSE", "DUEL", "THROW", "BLADE", "ELEMENT", "RESET", "CHARM", "GUST"]

@export var profile_path := "user://forest_profile.cfg"
var profile
var duel
var course
var forest = FOREST.new()
var runner = RUNNER.instantiate()
var fingers: Dictionary[int, StringName] = {}
var saw_touch := false
var jump_edge := false
var dash_edge := false
var ignore_keyboard := false

func _ready() -> void:
	add_child(forest)
	profile = PROGRESS.new(profile_path)
	profile.load_progress()
	_bind(&"left", KEY_A, 0, JOY_BUTTON_DPAD_LEFT)
	_bind(&"right", KEY_D, 0, JOY_BUTTON_DPAD_RIGHT)
	_bind(&"jump", KEY_SPACE, 0, JOY_BUTTON_A)
	_bind(&"dash", KEY_SHIFT, KEY_X, JOY_BUTTON_B)
	_bind(&"pause", KEY_ESCAPE, 0, JOY_BUTTON_START)
	_bind(&"reset", KEY_R)
	_bind(&"combat", KEY_C)
	_bind(&"course", KEY_V)
	_bind(&"charm", KEY_P)
	_bind(&"skill", KEY_L)
	_bind(&"throw", KEY_J, 0, JOY_BUTTON_X)
	_bind(&"blade", KEY_K, 0, JOY_BUTTON_Y)
	var left_axis := InputEventJoypadMotion.new()
	left_axis.axis = JOY_AXIS_LEFT_X
	left_axis.axis_value = -1
	InputMap.action_add_event(&"left", left_axis)
	var right_axis := InputEventJoypadMotion.new()
	right_axis.axis = JOY_AXIS_LEFT_X
	right_axis.axis_value = 1
	InputMap.action_add_event(&"right", right_axis)
	for box in TERRAIN:
		var body := StaticBody2D.new()
		var collider := CollisionShape2D.new()
		var shape := RectangleShape2D.new()
		shape.size = box.size
		collider.shape = shape
		body.position = box.get_center()
		body.add_child(collider)
		add_child(body)
	_spawn()

func _bind(action: StringName, key: int, alternate := 0, button := -1) -> void:
	if not InputMap.has_action(action):
		InputMap.add_action(action)
	for code in [key, alternate]:
		if code != 0:
			var event := InputEventKey.new()
			event.physical_keycode = code
			InputMap.action_add_event(action, event)
	if button >= 0:
		var joy := InputEventJoypadButton.new()
		joy.button_index = button
		InputMap.action_add_event(action, joy)

func _spawn() -> void:
	runner.position = SPAWN
	runner.dash_cooldown = 0.68 if profile.charm_equipped else 0.9
	runner.process_mode = Node.PROCESS_MODE_PAUSABLE
	add_child(runner)

func _button(index: int) -> Rect2:
	var size := get_viewport_rect().size
	var positions := [Vector2(28, size.y - 88), Vector2(120, size.y - 88),
		Vector2(size.x - 204, size.y - 88), Vector2(size.x - 112, size.y - 88),
		Vector2(size.x - 112, 20), Vector2(size.x - 204, 20), Vector2(size.x - 296, 20),
		Vector2(size.x - 204, size.y - 158), Vector2(size.x - 112, size.y - 158),
		Vector2(size.x - 296, size.y - 158), Vector2(size.x - 388, 20), Vector2(28, size.y - 158),
		Vector2(120, size.y - 158)]
	return Rect2(positions[index], Vector2(84, 60))

func _touch_at(at: Vector2) -> StringName:
	for i in BUTTONS.size():
		if (i < 7 or i == 10 or i == 11 or duel != null) and _button(i).has_point(at):
			return BUTTONS[i]
	return &""

func _input(event: InputEvent) -> void:
	if event is InputEventScreenTouch:
		saw_touch = true
		if not event.pressed or event.canceled:
			fingers.erase(event.index)
		else:
			var action := _touch_at(event.position)
			if action == &"pause":
				_toggle_pause()
			elif not get_tree().paused:
				match action:
					&"course": call_deferred("_toggle_course")
					&"combat": call_deferred("_toggle_duel")
					&"throw": duel.act(&"throw")
					&"blade": duel.act(&"dash_slash" if runner.dash_left > 0 else &"blade")
					&"element": duel.element = (duel.element + 1) % 5
					&"reset": call_deferred("_restart_mode")
					&"charm": _toggle_charm()
					&"skill": _gust()
				fingers[event.index] = action
				jump_edge = jump_edge or action == &"jump"
				dash_edge = dash_edge or action == &"dash"
	elif event is InputEventScreenDrag and fingers.has(event.index):
		var before := fingers[event.index]
		if before == &"left" or before == &"right" or before == &"":
			var action := _touch_at(event.position)
			fingers[event.index] = action if action == &"left" or action == &"right" else &""
	elif event.is_action_pressed(&"pause", false):
		_toggle_pause()
	elif not get_tree().paused and not ignore_keyboard:
		if event.is_action_pressed(&"combat", false):
			call_deferred("_toggle_duel")
		elif event.is_action_pressed(&"course", false):
			call_deferred("_toggle_course")
		elif event.is_action_pressed(&"charm", false):
			_toggle_charm()
		elif event.is_action_pressed(&"skill", false):
			_gust()
		elif duel != null:
			if event.is_action_pressed(&"throw", false):
				duel.act(&"throw")
			elif event.is_action_pressed(&"blade", false):
				duel.act(&"dash_slash" if runner.dash_left > 0 else &"blade")
			elif event is InputEventKey and event.pressed and event.physical_keycode in range(KEY_1, KEY_6):
				duel.element = event.physical_keycode - KEY_1
		jump_edge = jump_edge or event.is_action_pressed(&"jump", false)
		dash_edge = dash_edge or event.is_action_pressed(&"dash", false)

func _notification(what: int) -> void:
	if (what == NOTIFICATION_APPLICATION_FOCUS_OUT or what == NOTIFICATION_APPLICATION_PAUSED) and is_node_ready():
		_release_controls()

func _release_controls() -> void:
	fingers.clear()
	jump_edge = false
	dash_edge = false
	ignore_keyboard = true
	runner.clear_controls()

func _toggle_pause() -> void:
	_release_controls()
	get_tree().paused = not get_tree().paused
	queue_redraw()

func _toggle_course() -> void:
	if duel != null:
		_clear_duel()
	if course == null:
		course = COURSE.new()
		add_child(course)
	else:
		remove_child(course)
		course.queue_free()
		course = null
	_reset_runner()

func _clear_duel() -> void:
	remove_child(duel)
	duel.queue_free()
	duel = null

func _toggle_duel() -> void:
	if course != null:
		remove_child(course)
		course.queue_free()
		course = null
	if duel == null:
		duel = DUEL.new()
		duel.hero = runner
		add_child(duel)
	else:
		_clear_duel()
	_reset_runner()

func _reset_runner() -> void:
	remove_child(runner)
	runner.queue_free()
	runner = RUNNER.instantiate()
	_spawn()
	_release_controls()
	if duel != null:
		remove_child(duel)
		duel.queue_free()
		duel = DUEL.new()
		duel.hero = runner
		add_child(duel)

func _physics_process(delta: float) -> void:
	if get_tree().paused:
		return
	forest.tick(delta, runner.position.x)
	if Input.is_action_just_pressed(&"reset"):
		_restart_mode()
	elif runner.position.y > 780 and course == null:
		_reset_runner()
	if course != null:
		var retries: int = course.retries
		var completed: bool = course.complete
		course.tick(delta, runner)
		if course.retries != retries:
			forest.retry_sound.play()
			_release_controls()
		if course.complete and not completed:
			forest.clear_sound.play()
			if not profile.clear_course():
				push_warning("Could not save the course reward.")
	if duel != null:
		duel.tick(delta)
		if duel.hp <= 0:
			return
	if ignore_keyboard and not Input.is_anything_pressed():
		ignore_keyboard = false
	var left := &"left" in fingers.values() or (not ignore_keyboard and Input.is_action_pressed(&"left"))
	var right := &"right" in fingers.values() or (not ignore_keyboard and Input.is_action_pressed(&"right"))
	var held := &"jump" in fingers.values() or (not ignore_keyboard and Input.is_action_pressed(&"jump"))
	if jump_edge:
		forest.jump_sound.play()
	runner.set_controls(float(right) - float(left), held, jump_edge, dash_edge)
	jump_edge = false
	dash_edge = false
	queue_redraw()

func _toggle_charm() -> void:
	if profile.toggle_charm():
		runner.dash_cooldown = 0.68 if profile.charm_equipped else 0.9

func _gust() -> void:
	if duel != null and profile.charm_equipped:
		duel.gust()

func _restart_mode() -> void:
	if course == null:
		_reset_runner()
		return
	course.checkpoint = false
	course.complete = false
	course.token = false
	course.retry(runner)
	course.retries = 0
	_release_controls()

func _draw() -> void:
	for box in TERRAIN:
		draw_rect(box, Color("#1d323b"))
		draw_line(box.position, box.position + Vector2(box.size.x, 0), Color("#6b9893"), 3)
	var font := ThemeDB.fallback_font
	draw_string(font, Vector2(28, 40), "SHADOW WORLD  /  MOVEMENT SANDBOX",
		HORIZONTAL_ALIGNMENT_LEFT, -1, 22, Color("#d3e3e3"))
	draw_string(font, Vector2(28, 72), "A / D  Move    Space  Jump    Shift / X  Dash    R  Reset    Esc  Pause    C  Duel    V  Course",
		HORIZONTAL_ALIGNMENT_LEFT, -1, 17, Color("#a7bbc7"))
	var charm: String = "Equipped" if profile.charm_equipped else "Owned" if profile.charm_owned else "2 gold"
	draw_string(font, Vector2(575, 39), "Gold %d  |  P Wind charm: %s  |  L Gust" % [profile.gold, charm],
		HORIZONTAL_ALIGNMENT_LEFT, -1, 16, Color.GOLD)
	if saw_touch or OS.has_feature("mobile"):
		for i in BUTTONS.size():
			if i >= 7 and i != 10 and i != 11 and duel == null:
				continue
			var box := _button(i)
			var active: bool = BUTTONS[i] in fingers.values()
			draw_rect(box, Color("#729c9c") if active else Color(0.21, 0.32, 0.39, 0.84))
			draw_string(font, box.position + Vector2(0, 36), LABELS[i], HORIZONTAL_ALIGNMENT_CENTER,
				box.size.x, 15, Color.WHITE)
	if get_tree().paused:
		draw_string(font, Vector2(490, 120), "PAUSED", HORIZONTAL_ALIGNMENT_LEFT, -1, 24, Color.WHITE)
