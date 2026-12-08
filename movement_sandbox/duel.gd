extends Node2D

enum Result { COUNTER, SAME, NEUTRAL, BACKFIRE }
const MATCHUPS := [
	[1, 0, 0, 2, 0], # Enemy rows and player columns use Fire, Water, Wind, Electric, Mud.
	[0, 1, 2, 0, 0],
	[3, 2, 1, 0, 0],
	[2, 3, 2, 1, 0],
	[0, 0, 0, 0, 1],
]
const COLORS := [Color.CORAL, Color.SKY_BLUE, Color.PALE_GREEN, Color.GOLD, Color.PERU]
const NAMES := ["Fire", "Water", "Wind", "Electric", "Mud"]
const FOE_START := Vector2(288, 529)

var hero: CharacterBody2D
var foe := FOE_START
var foe_element := 0
var element := 1
var hp := 100
var foe_hp := 100
var attack_left := 0.0
var foe_left := 0.0
var attack_kind: StringName
var attack_element := 0
var attack_direction := 1.0
var released := false
var shot_live := false
var shot := Vector2.ZERO
var shot_dir := 1.0
var shot_element := 0
var shot_left := 0.0
var gust_cooldown := 0.0

static func contest(enemy: int, player: int) -> int:
	return MATCHUPS[enemy][player]

func act(kind: StringName) -> void:
	if hp <= 0 or attack_left > 0 or (kind == &"throw" and shot_live):
		return
	attack_kind = kind
	attack_element = element
	attack_direction = hero.facing
	attack_left = 0.34
	released = false

func gust() -> void:
	if gust_cooldown > 0 or attack_left > 0 or hp <= 0:
		return
	act(&"gust")
	attack_element = 2
	gust_cooldown = 1.8

func tick(delta: float) -> void:
	if hp <= 0:
		return
	gust_cooldown = maxf(0, gust_cooldown - delta)
	if attack_left > 0:
		attack_left = maxf(0, attack_left - delta)
		if attack_left <= 0.20 and not released:
			released = true
			if attack_kind == &"throw":
				shot_live = true
				shot = hero.global_position + Vector2(attack_direction * 15, -4)
				shot_dir = attack_direction
				shot_element = attack_element
				shot_left = 1.0
			else:
				var offset := foe - hero.global_position
				var reach := 110 if attack_kind == &"gust" else 76 if attack_kind == &"dash_slash" else 56
				if absf(offset.y) < 36 and offset.x * attack_direction >= 0 and absf(offset.x) < reach:
					_hit(attack_element, 34 if attack_kind == &"gust" else 50)
	if shot_live:
		var next := shot + Vector2(shot_dir * 490 * delta, 0)
		var ray := PhysicsRayQueryParameters2D.create(shot, next, 1)
		shot_left -= delta
		if shot_left <= 0 or not get_world_2d().direct_space_state.intersect_ray(ray).is_empty():
			shot_live = false
		elif foe_hp > 0 and absf(shot.y - foe.y) <= 25 and (
			minf(shot.x, next.x) <= foe.x + 11 and maxf(shot.x, next.x) >= foe.x - 11):
			shot_live = false
			_hit(shot_element, 34)
		shot = next
	if foe_hp > 0:
		var offset := hero.global_position - foe
		if foe_left > 0:
			var before := foe_left
			foe_left = maxf(0, foe_left - delta)
			if before > 0.32 and foe_left <= 0.32 and absf(offset.x) < 53 and absf(offset.y) < 35:
				_hurt(25)
		elif absf(offset.x) < 44 and absf(offset.y) < 35:
			foe_left = 0.67
		elif absf(offset.x) < 190:
			foe.x = clampf(move_toward(foe.x, hero.global_position.x, 73 * delta), 44, 370)
	queue_redraw()

func _hit(power: int, chip: int) -> void:
	if foe_hp == 0:
		return
	match contest(foe_element, power):
		Result.COUNTER:
			foe_hp = 0
		Result.SAME:
			foe_hp = 0
			_hurt(25)
		Result.NEUTRAL:
			foe_hp = maxi(0, foe_hp - chip)
		Result.BACKFIRE:
			_hurt(50)

func _hurt(amount: int) -> void:
	if hero.immune_left > 0:
		return
	hp = maxi(0, hp - amount)
	hero.knock_back(Vector2(260 * signf(hero.global_position.x - foe.x), -140))
	if hp == 0:
		hero.clear_controls()
		hero.visible = false
		hero.set_physics_process(false)
		shot_live = false

func _draw() -> void:
	if foe_hp > 0:
		var tint: Color = COLORS[foe_element]
		draw_circle(foe + Vector2(0, -16), 8, Color("#172331"))
		draw_line(foe + Vector2(0, -10), foe + Vector2(0, 9), tint, 16, true)
		draw_line(foe + Vector2(0, 7), foe + Vector2(-9, 25), Color("#87949b"), 5, true)
		draw_line(foe + Vector2(0, 7), foe + Vector2(9, 25), Color("#87949b"), 5, true)
		if foe_left > 0.32:
			draw_arc(foe, 29, 0, TAU, 24, Color.SALMON, 2, true)
	if shot_live:
		draw_line(shot - Vector2(shot_dir * 14, 0), shot, COLORS[shot_element], 4, true)
	if attack_left > 0 and attack_kind != &"throw":
		var angle := (0.34 - attack_left) * 6.0 - 1.3
		var center := hero.global_position + Vector2(attack_direction * 15, -4)
		var start := angle if attack_direction > 0 else PI - angle - 0.6
		draw_arc(center, 52 if attack_kind == &"gust" else 28, start, start + 0.6, 10, COLORS[attack_element], 3, true)
	var label := "HP %d   |   %s   |   Enemy %d   |   1–5 element   J throw   K blade   Dash + K slash" % [hp, NAMES[element], foe_hp]
	if hp == 0:
		label = "Defeated. Press R to retry."
	draw_string(ThemeDB.fallback_font, Vector2(28, 101), label, HORIZONTAL_ALIGNMENT_LEFT, -1, 17, Color.WHITE)
