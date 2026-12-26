# Paths relative to src. Keep application link order stable. Each .c belongs to
# exactly one executable. Test targets reuse these paths by unique filename.
function Get-BeyondBuildSources {
    $root = Join-Path (Split-Path $PSScriptRoot -Parent) 'src'
    $hostSources = @(
        'app/main.c','app/selector.c','app/layout.c',
        'app/tr2_session.c','app/tr3_session.c','app/tr4_session.c','app/tr5_session.c',
        'platform/windows/window.c','platform/windows/wave_output.c','platform/windows/audio_stream.c','platform/input/gamepad.c'
    )
    $application = $hostSources + @(
        'tr1/ai/enemies.c','tr1/ai/creature_move.c','tr1/ai/navigation.c','tr1/ai/creature.c','tr1/combat/pistols.c','tr1/world/hazards.c'
        'tr1/camera/dos_camera.c','tr1/world/object_contact.c','tr1/world/objects.c','tr1/player/slide.c','tr1/audio/sound_win.c','tr1/audio/sound.c','shared/audio/pcm.c'
        'tr1/coop/coop_lan.c','tr1/runtime/tr1_session.c','tr1/render/tr1_lightning_draw.c','tr1/render/room_visibility.c','tr1/encounters/gym.c','tr1/camera/follow_camera.c','tr1/player/air.c'
        'tr1/player/water.c','tr1/player/ledge.c','tr1/runtime/tr1_gameplay.c','tr1/player/movement.c','tr1/player/animation.c','tr1/player/ground.c'
        'tr1/world/collision.c','tr1/world/terrain.c','tr1/world/static.c','tr1/render/preview_pose.c','tr1/camera/preview_camera.c','tr1/data/level.c'
        'tr1/data/visual.c','tr1/runtime/lara_start.c','tr1/world/geometry.c','tr1/world/item_height.c','tr3/runtime/tr3_level_runtime.c','tr3/world/tr3_sector.c','tr3/ui/tr3_title.c'
        'tr3/data/tr3_level.c','tr1/vr/vr.c','tr1/modes/shooter.c','tr1/encounters/atlantean.c','tr1/media/cinematic.c','shared/media/movie.c'
        'tr1/encounters/folly.c','tr1/encounters/peru.c','shared/render/render_interpolation.c','tr1/render/lighting.c','tr1/ui/ui_dialog.c','tr1/save/save.c'
        'tr1/encounters/city.c','tr1/combat/combat.c','tr1/diagnostics/combat_fixture.c','tr1/ui/interface.c','tr1/inventory/ring.c','tr1/ui/text.c'
        'tr1/inventory/inventory.c','tr1/inventory/pickup.c','tr1/inventory/pickup_runtime.c','tr1/runtime/progression.c','tr3/media/tr3_movie.c','tr4/ui/tr4_title.c'
        'tr4/media/tr4_cutscene.c','tr4/runtime/tr4_gameplay.c',
        'tr5/ui/tr5_title.c','tr5/render/tr5_scene.c','tr5/data/tr5_world.c','tr5/runtime/tr5_level.c','tr5/camera/tr5_director.c','tr5/render/tr5_cinematic.c',
        'tr5/ui/tr5_inventory_view.c','tr5/ui/tr5_font.c','tr5/player/tr5_weapons.c','tr5/ai/tr5_creature.c','tr5/ai/tr5_dog.c','tr5/ai/tr5_rome.c','tr5/ai/tr5_rome_boss.c','tr5/ai/tr5_mechanical_head.c','tr5/ai/tr5_gunman.c','tr5/ai/tr5_guard.c','tr5/ai/tr5_chef.c','tr5/ai/tr5_submarine.c','tr5/player/tr5_combat.c','tr5/player/tr5_sight.c','tr5/player/tr5_targeting.c','tr5/objects/tr5_inventory.c','tr5/objects/tr5_objects.c','tr5/objects/tr5_trigger.c','tr5/objects/tr5_effects.c','tr5/objects/tr5_traps.c','tr5/objects/tr5_crane.c','tr5/objects/tr5_interaction.c','tr5/render/tr5_items.c',
        'tr5/player/tr5_motion.c','tr5/player/tr5_player.c','tr5/player/tr5_floor.c','tr5/player/tr5_collision.c',
        'tr5/player/tr5_static_collision.c','tr5/player/tr5_water.c','tr5/player/tr5_pose.c','tr5/camera/tr5_camera.c','tr5/render/tr5_lara.c',
        'tr4/runtime/tr4_runtime.c','tr4/runtime/tr4_host.c','tr4/settings/tr4_options.c'
        'tr4/startup/tr4_startup.c','tr2/data/tr2_level.c','tr2/ui/tr2_menu.c','tr2/modes/tr2_shooter.c','tr2/player/tr2_control.c','tr2/math/tr2_fixed.c'
        'tr2/render/tr2_skeleton.c','tr2/player/tr2_hair.c','tr2/render/tr2_lighting.c','tr2/world/tr2_geometry.c','tr2/player/tr2_animation.c','tr2/world/tr2_contact.c'
        'tr2/world/tr2_object_contact.c','tr2/player/tr2_ground.c','tr2/player/tr2_air.c','tr2/player/tr2_climb.c','tr2/player/tr2_ladder.c','tr2/player/tr2_water.c'
        'tr2/camera/tr2_camera.c','tr2/world/tr2_world.c','tr2/world/tr2_home_objects.c','tr2/ai/tr2_navigation.c','tr2/inventory/tr2_inventory.c','tr2/world/tr2_traps.c'
        'tr2/world/tr2_block.c','tr2/vehicles/tr2_boat.c','tr2/vehicles/tr2_snowmobile.c','tr2/world/tr2_hazards.c','tr2/combat/tr2_combat.c','tr2/combat/tr2_flare.c'
        'tr2/ai/tr2_enemy.c','tr2/runtime/tr2_level_runtime.c','tr2/save/tr2_scores.c','tr2/audio/tr2_audio.c','tr2/save/tr2_save.c'
        'tr2/render/tr2_room_priority.c'
    )
    $startup = 'tr4/startup/tr4_startup_player.c'
    $files = @{}
    foreach ($relative in ($application + $startup)) {
        $name = [IO.Path]::GetFileName($relative)
        $path = Join-Path $root $relative
        if ($files.ContainsKey($name)) { throw "Duplicate build filename: $name" }
        if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { throw "Missing build source: $relative" }
        $files[$name] = $path
    }
    $main = @($application | ForEach-Object { $files[[IO.Path]::GetFileName($_)] })
    # Standalone TR1 tests have no window, network, audio device or other game hosts.
    $hostNames = $hostSources | ForEach-Object { [IO.Path]::GetFileName($_) }
    $tr1 = @($main | Where-Object {
        $leaf = [IO.Path]::GetFileName($_)
        $leaf -notin $hostNames -and $leaf -notmatch '^tr[2-5]_' -and $leaf -notin @('tr1_session.c','tr1_lightning_draw.c','sound_win.c','coop_lan.c')
    })
    $tr2Probe = @(
        'tr2_level.c','tr2_shooter.c','tr2_control.c','tr2_fixed.c','tr2_skeleton.c','tr2_hair.c'
        'tr2_lighting.c','tr2_geometry.c','tr2_animation.c','tr2_contact.c','tr2_object_contact.c','tr2_air.c'
        'tr2_climb.c','tr2_ladder.c','tr2_water.c','tr2_camera.c','tr2_world.c','tr2_home_objects.c'
        'tr2_navigation.c','tr2_inventory.c','tr2_traps.c','tr2_block.c','tr2_boat.c','tr2_snowmobile.c'
        'tr2_hazards.c','tr2_combat.c','tr2_flare.c','tr2_save.c','tr2_ground.c'
    )
    $probe = foreach ($name in $tr2Probe) {
        if (-not $files[$name]) { throw "Missing TR2 probe source: $name" }
        $files[$name]
    }
    return @{
        Application = $main
        StartupPlayer = $files[[IO.Path]::GetFileName($startup)]
        Layout = $files['layout.c']
        TR1 = $tr1
        TR2Probe = $probe
        TR2Arrival = @($probe) + $files['tr2_enemy.c']
        Camera = $files['preview_camera.c']
        Visibility = @($files['room_visibility.c'], $files['preview_camera.c'])
        SoundOutput = @($files['sound_win.c'], $files['wave_output.c'], $files['audio_stream.c'])
        Interpolation = $files['render_interpolation.c']
        PCM = $files['pcm.c']
        Movie = $files['movie.c']
    }
}

function Resolve-BeyondCompiler {
    param([string]$Compiler)
    if (!$Compiler) {
        $Compiler = Join-Path (Split-Path $PSScriptRoot -Parent) 'work/toolchain/zig-x86_64-windows-0.15.2/zig.exe'
        if (!(Test-Path -LiteralPath $Compiler)) { $Compiler = 'zig' }
    }
    $command = Get-Command $Compiler -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
    if (!$command) { throw 'Install Zig 0.15.2 and add it to PATH, or pass -Compiler <path to zig.exe>.' }
    return $command.Source
}
