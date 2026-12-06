class_name Squid1
extends Squid
@export var body_mmi_target: MMITarget
@export var xtal_target: XtalTarget

func set_mmi(body_mmi: MMITracker, xtal_mmi: MMITracker):
    body_mmi.track(body_mmi_target)
    xtal_target.set_mmi(xtal_mmi)
