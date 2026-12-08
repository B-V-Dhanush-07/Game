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

func _run() -> void:
	var sandbox = SANDBOX.instantiate()
	sandbox.profile_path = ""
	root.add_child(sandbox)
	sandbox._toggle_course()
	await _ticks(5)
	var course = sandbox.course
	var hero = sandbox.runner
	hero.position = course.CHECKPOINT
	await _ticks(2)
	_check(course.checkpoint, "Checkpoint must activate on arrival")
	hero.position = course.TOKEN
	await _ticks(2)
	_check(course.token, "Relic must be recorded on arrival")
	hero.position = Vector2(831, 528)
	hero.velocity = Vector2.ZERO
	course.elapsed = 0.85
	await _ticks(2)
	_check(course.retries == 0, "Fire warning must be harmless")
	course.elapsed = 1.2
	await _ticks(2)
	_check(course.retries == 1 and hero.position.distance_to(course.CHECKPOINT) < 4,
		"Active fire must reset to the checkpoint")
	_check(course.token and course.elapsed < 0.1, "Retry must retain the relic and reset the trap clock")
	hero.position = Vector2(350, 530)
	await _ticks(2)
	_check(course.retries == 2, "Touching spikes must retry")
	hero.position = course.saw()
	await _ticks(2)
	_check(course.retries == 3, "Touching the saw must retry")
	hero.position = course.lift.position - Vector2(0, 34)
	hero.velocity = Vector2.ZERO
	await _ticks(25)
	_check(hero.is_on_floor() and absf(hero.position.y - (course.lift.position.y - 32)) < 5,
		"Moving lift must carry a standing character")
	hero.position = course.EXIT.get_center()
	await _ticks(2)
	_check(course.complete, "Exit must record course completion")
	await _ticks(25)
	sandbox.queue_free()
	await _ticks(4)
	print("Course checks finished with %d failures" % failures)
	quit(1 if failures else 0)
