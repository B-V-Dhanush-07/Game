extends Node2D

const SPIKES := Rect2(340, 534, 34, 21)
const JETS := Rect2(816, 496, 30, 59)
const CHECKPOINT := Vector2(539, 529)
const TOKEN := Vector2(972, 405)
const EXIT := Rect2(1030, 385, 27, 47)

var elapsed := 0.0
var checkpoint := false
var token := false
var complete := false
var retries := 0
var lift := AnimatableBody2D.new()

func _ready() -> void:
	var collider := CollisionShape2D.new()
	var shape := RectangleShape2D.new()
	shape.size = Vector2(84, 12)
	collider.shape = shape
	lift.position = Vector2(776, 522)
	lift.add_child(collider)
	add_child(lift)

func tick(delta: float, hero: CharacterBody2D) -> void:
	if complete:
		return
	elapsed += delta
	lift.position.y = 522 - 113 * (0.5 - 0.5 * cos(elapsed * 1.6))
	if absf(hero.global_position.x - CHECKPOINT.x) < 40 and absf(hero.global_position.y - CHECKPOINT.y) < 24:
		checkpoint = true
	if hero.global_position.distance_to(TOKEN) < 22:
		token = true
	if EXIT.has_point(hero.global_position):
		complete = true
	var body := Rect2(hero.global_position - Vector2(10, 22), Vector2(20, 44))
	if hero.position.y > 780 or body.intersects(SPIKES) or (
		jet_active() and body.intersects(JETS)) or body.grow(15).has_point(saw()):
		retry(hero)
	queue_redraw()

func jet_active() -> bool:
	var clock := fposmod(elapsed, 2.4)
	return clock >= 1.08 and clock < 1.92

func saw() -> Vector2:
	return Vector2(678, 446 + sin(elapsed * 2.2) * 53)

func retry(hero: CharacterBody2D) -> void:
	retries += 1
	elapsed = 0
	lift.position.y = 522
	hero.position = CHECKPOINT if checkpoint else Vector2(125, 510)
	hero.velocity = Vector2.ZERO
	hero.dash_left = 0
	hero.cooldown = 0
	hero.coyote = 0
	hero.steering_lock = 0
	hero.air_dash = true
	hero.air_jump = true
	hero.clear_controls()

func _draw() -> void:
	for i in range(3):
		var x := SPIKES.position.x + 11 * i
		draw_colored_polygon(PackedVector2Array([Vector2(x, 555), Vector2(x + 5, 534),
			Vector2(x + 11, 555)]), Color.LIGHT_SLATE_GRAY)
	var warning := fposmod(elapsed, 2.4) >= 0.8 and fposmod(elapsed, 2.4) < 1.08
	draw_rect(JETS if jet_active() else Rect2(JETS.end - Vector2(30, 5), Vector2(30, 5)),
		Color.ORANGE_RED if jet_active() or warning else Color.SLATE_GRAY)
	draw_line(Vector2(678, 393), Vector2(678, 499), Color.SLATE_GRAY, 2)
	draw_circle(saw(), 15, Color.LIGHT_SLATE_GRAY)
	for tooth in range(10):
		var direction := Vector2.RIGHT.rotated(elapsed * 8 + tooth * TAU / 10)
		draw_line(saw() + direction * 9, saw() + direction * 19, Color.LIGHT_SLATE_GRAY, 4)
	draw_rect(Rect2(lift.position - Vector2(42, 6), Vector2(84, 12)), Color.CADET_BLUE)
	draw_line(CHECKPOINT + Vector2(0, -24), CHECKPOINT + Vector2(0, 26), Color.WHITE, 2)
	draw_rect(Rect2(CHECKPOINT - Vector2(17, 24), Vector2(17, 12)),
		Color.PALE_GREEN if checkpoint else Color.SLATE_GRAY)
	if not token:
		draw_circle(TOKEN, 8, Color.GOLD)
	draw_rect(EXIT, Color.PALE_GREEN, false, 2)
	var label := "TRAP COURSE   |   Retries %d   |   Relic %d/1" % [retries, int(token)]
	if complete:
		label = "Course complete   |   Retries %d   |   Relic %d/1   |   R to replay" % [retries, int(token)]
	draw_string(ThemeDB.fallback_font, Vector2(28, 101), label, HORIZONTAL_ALIGNMENT_LEFT, -1, 17, Color.WHITE)
