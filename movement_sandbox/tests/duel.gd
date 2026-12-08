extends SceneTree

const SANDBOX = preload("res://sandbox.tscn")
const DUEL = preload("res://duel.gd")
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

func _run() -> void:
	var expected := ["10020", "01200", "32100", "23210", "00001"]
	for enemy in range(5):
		for player in range(5):
			_check(DUEL.contest(enemy, player) == int(expected[enemy][player]), "Ordered matchup")
	var sandbox = SANDBOX.instantiate()
	sandbox.profile_path = ""
	root.add_child(sandbox)
	sandbox._toggle_duel()
	await _ticks(30)
	var duel = sandbox.duel
	duel.act(&"throw")
	await _ticks(33)
	_check(duel.foe_hp == 0 and duel.hp == 100, "Water shot must defeat a Fire target")
	sandbox._reset_runner()
	await _ticks(30)
	duel = sandbox.duel
	sandbox.runner.position.x = 246
	duel.element = 3
	duel.act(&"blade")
	await _ticks(21)
	_check(duel.foe_hp == 50, "Neutral melee must hit only once")
	sandbox._reset_runner()
	await _ticks(30)
	duel = sandbox.duel
	sandbox.runner.position.x = 225
	duel.act(&"dash_slash")
	await _ticks(15)
	_check(duel.foe_hp == 0, "Dash slash must reach beyond blade range")
	sandbox._reset_runner()
	await _ticks(30)
	duel = sandbox.duel
	duel.hp = 25
	sandbox.runner.position.x = 247
	await _ticks(35)
	_check(duel.hp == 0 and not sandbox.runner.is_physics_processing(), "Enemy strike must end the run at zero health")
	print("Combat checks finished with %d failures" % failures)
	quit(1 if failures else 0)
