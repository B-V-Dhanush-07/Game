extends SceneTree

const SANDBOX = preload("res://sandbox.tscn")
var scene
var failures := 0

func _initialize() -> void:
	call_deferred("_run")

func touch(button: int, down: bool) -> void:
	var event := InputEventScreenTouch.new()
	event.index = button
	event.pressed = down
	event.position = scene._button(button).get_center()
	scene._input(event)

func until_x(x: float, budget := 120) -> void:
	for i in budget:
		if scene.runner.position.x >= x:
			return
		await physics_frame

func ticks(count: int) -> void:
	for i in count:
		await physics_frame

func check(condition: bool, message: String) -> void:
	if not condition:
		failures += 1
		push_error(message)

func _run() -> void:
	scene = SANDBOX.instantiate()
	scene.profile_path = ""
	root.add_child(scene)
	touch(5, true)
	touch(5, false)
	await ticks(25)
	check(scene.course != null, "Touch entry must open the course")
	touch(1, true)
	await until_x(302)
	touch(3, true)
	await until_x(392)
	touch(2, true)
	await ticks(8)
	touch(2, false)
	await until_x(528)
	touch(1, false)
	touch(3, false)
	await ticks(30)
	check(scene.course.checkpoint, "Touch run must reach the checkpoint")
	touch(1, true)
	touch(3, true)
	await ticks(17)
	touch(1, false)
	touch(3, false)
	await ticks(1)
	touch(3, true)
	await ticks(6)
	touch(1, true)
	await until_x(601, 45)
	touch(1, false)
	await ticks(43)
	touch(3, false)
	check(scene.runner.position.y < 407, "Touch double jump must reach the first wall top")
	touch(1, true)
	touch(3, true)
	await until_x(726, 50)
	touch(1, false)
	await ticks(35)
	touch(3, false)
	check(scene.runner.position.y < 351, "Touch jump must reach the second wall top")
	touch(1, true)
	touch(3, true)
	await until_x(787, 45)
	touch(2, true)
	await ticks(9)
	touch(2, false)
	await until_x(961, 60)
	touch(1, false)
	touch(3, false)
	await ticks(40)
	if scene.runner.position.x > 993 and not scene.course.token:
		touch(0, true)
		for i in range(30):
			if scene.course.token:
				break
			await physics_frame
		touch(0, false)
	check(scene.course.token, "Touch run must reach the relic")
	touch(1, true)
	await until_x(1042, 45)
	touch(1, false)
	await ticks(2)
	check(scene.course.complete, "Touch run must finish at the exit")
	scene.queue_free()
	await ticks(4)
	print("Touch slice checks finished with %d failures" % failures)
	quit(1 if failures else 0)
