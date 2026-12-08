extends CharacterBody2D

@export var run_speed := 240.0
@export var acceleration := 2400.0
@export var braking := 3000.0
@export var gravity := 1600.0
@export var jump_speed := 560.0
@export var second_jump_speed := 500.0
@export var fall_cap := 900.0
@export var slide_cap := 100.0
@export var dash_speed := 720.0
@export var dash_duration := 0.18
@export var dash_cooldown := 0.9
@export var coyote_time := 0.10
@export var jump_buffer_time := 0.12

var facing := 1.0
var move_axis := 0.0
var jump_held := false
var jump_buffer := 0.0
var coyote := 0.0
var dash_left := 0.0
var cooldown := 0.0
var steering_lock := 0.0
var air_jump := true
var air_dash := true
var sliding := false
var landing := 0.0
var stride := 0.0
var hurt_left := 0.0
var immune_left := 0.0

func set_controls(axis: float, held: bool, jump_pressed: bool, dash_pressed: bool) -> void:
	move_axis = axis
	jump_held = held
	if axis != 0 and steering_lock == 0 and dash_left == 0 and hurt_left == 0:
		facing = signf(axis)
	if jump_pressed and hurt_left == 0:
		jump_buffer = jump_buffer_time
	if dash_pressed and hurt_left == 0 and cooldown == 0 and (is_on_floor() or air_dash):
		if not is_on_floor():
			air_dash = false
		dash_left = dash_duration
		cooldown = dash_cooldown
		velocity = Vector2(facing * dash_speed, 0)

func clear_controls() -> void:
	move_axis = 0
	jump_held = false
	jump_buffer = 0

func knock_back(impulse: Vector2) -> void:
	if immune_left > 0:
		return
	immune_left = 0.7
	hurt_left = 0.18
	dash_left = 0
	jump_buffer = 0
	velocity = impulse.limit_length(480)

func _physics_process(delta: float) -> void:
	var grounded := is_on_floor()
	var diving_speed := velocity.y
	landing = maxf(0, landing - delta)
	cooldown = maxf(0, cooldown - delta)
	steering_lock = maxf(0, steering_lock - delta)
	hurt_left = maxf(0, hurt_left - delta)
	immune_left = maxf(0, immune_left - delta)
	coyote = coyote_time if grounded else maxf(0, coyote - delta)
	sliding = false

	if dash_left > 0:
		dash_left = maxf(0, dash_left - delta)
	else:
		var wall_normal := get_wall_normal() if is_on_wall() else Vector2.ZERO
		var presses_wall := wall_normal.x * move_axis < 0
		if steering_lock == 0 and hurt_left == 0:
			var rate := braking if move_axis == 0 else acceleration
			velocity.x = move_toward(velocity.x, move_axis * run_speed, rate * delta)
		if jump_buffer > 0 and hurt_left == 0:
			if not grounded and presses_wall and steering_lock == 0:
				velocity = Vector2(wall_normal.x * run_speed * 1.35, -jump_speed)
				facing = signf(wall_normal.x)
				steering_lock = 0.16
				_consume_jump()
			elif coyote > 0:
				velocity.y = -jump_speed
				_consume_jump()
			elif air_jump and not grounded:
				air_jump = false
				velocity.y = -second_jump_speed
				_consume_jump()
		if not jump_held and hurt_left == 0 and velocity.y < -second_jump_speed * 0.48:
			velocity.y = -second_jump_speed * 0.48
		sliding = not grounded and presses_wall and velocity.y >= 0 and steering_lock == 0 and hurt_left == 0
		velocity.y = minf(velocity.y + gravity * delta, slide_cap if sliding else fall_cap)

	jump_buffer = maxf(0, jump_buffer - delta)
	move_and_slide()
	if is_on_wall() and dash_left > 0:
		dash_left = 0
	if is_on_floor():
		air_jump = true
		air_dash = true
		if not grounded and diving_speed > 230:
			landing = 0.14
	stride += absf(velocity.x) * delta * 0.065
	queue_redraw()

func _consume_jump() -> void:
	jump_buffer = 0
	coyote = 0

func _draw() -> void:
	var ink := Color("#172331")
	var steel := Color("#718d9e")
	var squash := landing * 24
	var step := sin(stride) * minf(absf(velocity.x) / 24, 10)
	var lean := facing * (4 if dash_left > 0 or absf(velocity.x) > 30 else 0)
	var hip := Vector2(0, 4 + squash)
	var head := Vector2(lean, -19 + squash)
	var front := Vector2(step, 25)
	var back := Vector2(-step, 25)
	if not is_on_floor():
		front = Vector2(facing * 9, 18 if velocity.y < 0 else 22)
		back = Vector2(-facing * 8, 14 if sliding else 19)
	draw_line(hip, front, steel, 6, true)
	draw_line(hip, back, ink, 7, true)
	draw_line(hip, head, steel, 13, true)
	draw_circle(head, 8, ink)
	draw_line(head, head + Vector2(facing * 8, 0), Color("#f1bc80"), 2)
	draw_line(head, head + Vector2(-facing * (17 + absf(velocity.x) * 0.026), 5 + sin(stride) * 2),
		Color("#c65061"), 3, true)
	if landing > 0:
		for i in range(5):
			var spread := (0.14 - landing) * (75 + i * 17)
			draw_circle(Vector2(spread * (1 if i % 2 else -1), 25 - (i % 3) * spread * 0.28),
				2, Color(0.62, 0.71, 0.70, landing * 3))
