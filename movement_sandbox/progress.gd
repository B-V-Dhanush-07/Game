extends RefCounted

const REWARD := 3
const CHARM_PRICE := 2
var path: String
var gold := 0
var course_cleared := false
var charm_owned := false
var charm_equipped := false

func _init(save_path: String) -> void:
	path = save_path

func load_progress() -> void:
	if path.is_empty():
		return
	for candidate in [path, path + ".bak"]:
		var file := ConfigFile.new()
		if file.load(candidate) != OK or file.get_value("profile", "version", 0) != 1:
			continue
		var saved_gold = file.get_value("profile", "gold", -1)
		var cleared = file.get_value("profile", "forest_cleared", null)
		var owned = file.get_value("profile", "charm_owned", null)
		var equipped = file.get_value("profile", "charm_equipped", null)
		if not (saved_gold is int and saved_gold >= 0 and cleared is bool and owned is bool and equipped is bool):
			continue
		if equipped and not owned:
			continue
		gold = saved_gold
		course_cleared = cleared
		charm_owned = owned
		charm_equipped = equipped
		return

func clear_course() -> bool:
	if course_cleared:
		return true
	course_cleared = true
	gold += REWARD
	if _save():
		return true
	course_cleared = false
	gold -= REWARD
	return false

func toggle_charm() -> bool:
	if not charm_owned and gold < CHARM_PRICE:
		return false
	var old_gold := gold
	var old_owned := charm_owned
	var old_equipped := charm_equipped
	if not charm_owned:
		gold -= CHARM_PRICE
		charm_owned = true
	charm_equipped = not charm_equipped
	if _save():
		return true
	gold = old_gold
	charm_owned = old_owned
	charm_equipped = old_equipped
	return false

func _save() -> bool:
	if path.is_empty():
		return true
	var file := ConfigFile.new()
	file.set_value("profile", "version", 1)
	file.set_value("profile", "gold", gold)
	file.set_value("profile", "forest_cleared", course_cleared)
	file.set_value("profile", "charm_owned", charm_owned)
	file.set_value("profile", "charm_equipped", charm_equipped)
	var temporary := path + ".tmp"
	if file.save(temporary) != OK:
		return false
	if FileAccess.file_exists(path):
		var previous := ConfigFile.new()
		if previous.load(path) == OK and previous.get_value("profile", "version", 0) == 1:
			if DirAccess.copy_absolute(path, path + ".bak") != OK:
				return false
	return DirAccess.rename_absolute(temporary, path) == OK
