extends SceneTree

const PROGRESS = preload("res://progress.gd")
const SANDBOX = preload("res://sandbox.tscn")
const TEST_PATH := "user://progress_test.cfg"
var failures := 0

func _initialize() -> void:
	call_deferred("_run")

func _check(condition: bool, message: String) -> void:
	if not condition:
		failures += 1
		push_error(message)

func _run() -> void:
	_cleanup()
	var progress = PROGRESS.new(TEST_PATH)
	_check(not progress.toggle_charm(), "Charm must require enough gold")
	_check(progress.clear_course() and progress.clear_course() and progress.gold == 3,
		"Course reward must be granted once")
	_check(progress.toggle_charm() and progress.gold == 1 and progress.charm_equipped,
		"Purchase must charge and equip once")
	var loaded = PROGRESS.new(TEST_PATH)
	loaded.load_progress()
	_check(loaded.charm_owned and loaded.charm_equipped and loaded.course_cleared and loaded.gold == 1,
		"Fresh profile must load saved ownership, equipment, and currency")
	_check(loaded.toggle_charm() and loaded.gold == 1 and not loaded.charm_equipped,
		"Unequip must not charge again")
	var broken := FileAccess.open(TEST_PATH, FileAccess.WRITE)
	broken.store_string("broken save")
	broken.close()
	var sandbox = SANDBOX.instantiate()
	sandbox.profile_path = TEST_PATH
	root.add_child(sandbox)
	_check(sandbox.profile.charm_equipped and sandbox.runner.dash_cooldown < 0.9,
		"Backup must recover equipment and apply the upgrade")
	sandbox._toggle_duel()
	for i in range(26):
		await physics_frame
	sandbox.runner.position.x = 198
	sandbox._gust()
	for i in range(13):
		await physics_frame
	_check(sandbox.duel.foe_hp == 0 and sandbox.duel.gust_cooldown > 0,
		"Gust must use the Wind counter and start its cooldown")
	sandbox.queue_free()
	await process_frame
	_cleanup()
	print("Progress checks finished with %d failures" % failures)
	quit(1 if failures else 0)

func _cleanup() -> void:
	for suffix in ["", ".bak", ".tmp"]:
		if FileAccess.file_exists(TEST_PATH + suffix):
			DirAccess.remove_absolute(TEST_PATH + suffix)
