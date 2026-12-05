class_name BoidSimMainWorld
extends BoidSim

func _on_projectile_hit(hit: ProjectileHit):
    if hit is ProjectileHitBoid:
        var health: int = get_health(hit.boid)
        health -= 1
        set_health(hit.boid, health)
        
        if health <= 0:
            print("Tried removing boid ", hit.boid)
            remove(hit.boid)
        else:
            set_flash(hit.boid, 1.0 / 20.0)
            set_velocity(hit.boid, get_velocity(hit.boid) * 0.1)

func add_projectile(projectile: Projectile):
    projectile.projectile_hit.connect(_on_projectile_hit)
