extends SpiderlingSim

func add_egg(egg: SpiderEgg):
	egg.spider_egg_finished.connect(_on_egg_finished)

func _on_egg_finished(egg: SpiderEgg):
	for i in range(5):
		create_spiderling(egg.position)
