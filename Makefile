BLENDER       ?= blender
OBJ_EXPORT_SCRIPT ?= blender-obj-export.py
GLB_EXPORT_SCRIPT ?= blender-glb-export.py
VAT_EXPORT_SCRIPT ?= blender-vat-glb-export.py

PROJECT_NAME = 'DianeDaggers'

EXPORT_DIR = export/$(PROJECT_NAME)

EXPORT_WEB_TARGET = $(EXPORT_DIR)/Web/$(PROJECT_NAME).html

OBJ_BLEND_FILES ?= \
	Arena/Tile.blend \
	Blood3D/Blood1.blend \
	Blood3D/Blood2.blend \
	Blood3D/Blood3.blend \
	Centipede/Centipede1/Head/Centipede1Head.blend \

GLB_BLEND_FILES ?= \
	PlayerController/Hoof.blend \
	Blend/PinkiePie/PinkiePie.blend \
	Xtal/Xtal.blend \
	Squids/Squid1/squid1.blend \
	Squids/Squid2/squid2.blend \
	Skulls/Skull1/skull1.blend \
	Skulls/Skull2/skull2.blend \
	Skulls/Skull3/skull3.blend \
	Skulls/Skull4/skull4.blend \
	Spiders/Egg1/Spider1Egg.blend \
	Gibs/Cupcake/CupcakeGib.blend \
	Gibs/Ball1/Ball1.blend \
	Gibs/Hat1/Hat1Gib.blend \
	ConfettiMesh/ConfettiMesh.blend \

VAT_BLEND_FILES := \
	Centipede/Centipede1/Segment/Centipede1Segment.blend \
	Spiders/Spiderling/Spiderling.blend

OBJ_FILES := $(OBJ_BLEND_FILES:.blend=.obj)
GLB_FILES := $(GLB_BLEND_FILES:.blend=.glb)
VAT_FILES := $(VAT_BLEND_FILES:.blend=.glb)


all: $(OBJ_FILES) $(GLB_FILES) $(VAT_FILES)
	@echo $(OBJ_FILES)

$(GLB_FILES): %.glb: %.blend $(GLB_EXPORT_SCRIPT)
	$(BLENDER) --background "$<" --python $(GLB_EXPORT_SCRIPT) -- "$@"

$(VAT_FILES): %.glb: %.blend $(VAT_EXPORT_SCRIPT)
	$(BLENDER) --background "$<" --python $(VAT_EXPORT_SCRIPT) -- "$@"

%.obj: %.blend $(EXPORT_SCRIPT)
	$(BLENDER) --background "$<" --python $(OBJ_EXPORT_SCRIPT) -- "$@"

web: build
	@mkdir -p $(dir $(EXPORT_WEB_TARGET))
	godot --headless --export-release "Web" $(EXPORT_WEB_TARGET)

web-profile: build
	@mkdir -p $(dir $(EXPORT_WEB_TARGET))
	godot --headless --export-debug "Web" $(EXPORT_WEB_TARGET)

test-web:
	rm -rf export
	make web
	python3 test-web.py $(dir $(EXPORT_WEB_TARGET))

test-desktop:
	scons
	godot

profile-web:
	rm -rf export
	make web-profile
	python3 test-web.py $(dir $(EXPORT_WEB_TARGET))

clean:
	scons -c
	rm -rf build
	rm -rf bin

build:
	scons platform=linux
	scons platform=web target=template_release dlink_enabled=yes threads=no
	scons platform=web target=template_debug debug_symbols=yes
