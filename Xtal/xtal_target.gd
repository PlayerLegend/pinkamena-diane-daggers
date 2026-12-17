class_name XtalTarget

extends StaticBody3D

signal xtal_died(xtal: XtalTarget)
signal xtal_damaged(xtal: XtalTarget)

@export var health: int = 10
@onready var multi_mesh_user_3d: MultiMeshUser3D = $MultiMeshUser3D

func _now() -> float:
	return Time.get_ticks_msec() * 0.001

func flash():
	multi_mesh_user_3d.custom.r = 1.0 / 20.0;
	
func _process(delta: float):
	multi_mesh_user_3d.custom.r = max(0, multi_mesh_user_3d.custom.r - delta)

func take_damage(amount: int):
	if health <= 0:
		return
	health -= amount
	flash()
	if health <= 0:
		collision_layer = 0
		visible = false
		xtal_died.emit(self)
	else:
		xtal_damaged.emit()
		
