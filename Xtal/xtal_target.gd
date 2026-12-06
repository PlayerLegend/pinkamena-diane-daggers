class_name XtalTarget

extends StaticBody3D

signal xtal_died(xtal: XtalTarget)
signal xtal_damaged(xtal: XtalTarget)

@onready var hit_sound: AudioStreamPlayer3D = $HitSound

@export var health: int = 10
@onready var mmi_target: MMITarget = $MMITarget

func _now() -> float:
    return Time.get_ticks_msec() * 0.001

func flash():
    mmi_target.mmi_custom.r = 1.0 / 20.0;
    
func _process(delta: float):
    mmi_target.mmi_custom.r = max(0, mmi_target.mmi_custom.r - delta)
    print(mmi_target.mmi_custom)

func take_damage(amount: int):
    if health <= 0:
        return
    health -= amount
    flash()
    hit_sound.play()
    xtal_damaged.emit()
    if health <= 0:
        collision_layer = 0
        visible = false
        xtal_died.emit(self)
        
func set_mmi(xtal_mmi: MMITracker):
    xtal_mmi.track(mmi_target)
    print("SET XTAL MMI")
    
