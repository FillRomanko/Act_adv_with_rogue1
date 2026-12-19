"""One-time editor bootstrap. Existing assets are preserved."""
import unreal as u
import json

assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
base = '/Game/Dungeon/Data'

def table(name, struct, rows):
    path = base + '/DT_' + name
    if assets.does_asset_exist(path):
        return
    factory = u.DataTableFactory()
    factory.set_editor_property('struct', struct.static_struct())
    data = tools.create_asset('DT_' + name, base, u.DataTable, factory)
    defaults = {
        'RoomGeneration': dict(WallThickness=100,DoorWidth=300,DoorHeight=400,AttackInterval=.35,Reach=330,AttackPower=50,HitGrace=1,MaxHP=100),
        'Difficulty': dict(MovingTrapSpeedMultiplier=1,TrapDamage=10,bAllowBuffs=True,MinBuffCount=0,MaxBuffCount=2,
                           BuffDuration=5,bAllowDebuffs=True,MinDebuffCount=0,MaxDebuffCount=2,DebuffDuration=3,
                           bHasHealthPickup=False,HealthPickupAmount=25,bAllowMysteryPickup=True,MysteryPickupChance=.3),
        'Traps': dict(RowName='None',BaseDamage=10,MoveSpeed=175,MoveDistance=175,MaxHealth=100,Mesh='None',TrapClass='None'),
        'Buffs': dict(RowName='None',DefaultDuration=5,Magnitude=.5,Description='',Mesh='None',ParticleEffect='None',BuffClass='None'),
        'Debuffs': dict(RowName='None',DefaultDuration=3,Description='',Mesh='None',ParticleEffect='None',DebuffClass='None')
    }
    payload = [dict(defaults[name], Name=key, **values) for key, values in rows.items()]
    if not u.DataTableFunctionLibrary.fill_data_table_from_json_string(data, json.dumps(payload)):
        raise RuntimeError(path)
    assets.save_loaded_asset(data, False)

table('RoomGeneration', u.RoomGenerationParams, {'Default':dict(MinRooms=6,MaxRooms=10,RoomSize=2800)})
table('Difficulty', u.DifficultyParams, {
    'Normal':dict(Difficulty='Normal',MinTrapCount=3,MaxTrapCount=5,MinBuffCount=1,MaxDebuffCount=1),
    'Hard':dict(Difficulty='Hard',MinTrapCount=6,MaxTrapCount=9,MovingTrapSpeedMultiplier=1.5,
                TrapDamage=15,MaxBuffCount=1,MinDebuffCount=1,bHasHealthPickup=True,HealthPickupAmount=30)})
table('Traps', u.TrapData, {
    'Pendulum':dict(TrapType='Moving',MoveSpeed=175,MoveDistance=175,Durability='Metal'),
    'Block':dict(TrapType='Static',Durability='Wood',MaxHealth=50),
    'RedCone':dict(TrapType='Static',Durability='Metal')})
table('Buffs', u.BuffData, {
    'Slow':dict(BuffType='SlowTraps',Magnitude=0.55),
    'Phase':dict(BuffType='PhaseThroughStatic')})
table('Debuffs', u.DebuffData, {'Heavy':dict(DebuffType='SlowPlayer',Magnitude=0.45)})

level = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
path = '/Game/Dungeon/Maps/Lvl_Dungeon'
if not assets.does_asset_exist(path):
    if not level.new_level(path):
        raise RuntimeError(path)
    def spawn(cls, z, pitch=0):
        return actors.spawn_actor_from_class(cls, u.Vector(0,0,z), u.Rotator(roll=0,pitch=pitch,yaw=-30))
    spawn(u.PlayerStart, 110)
    spawn(u.DirectionalLight, 1200, -55)
    spawn(u.SkyAtmosphere, 0)
    spawn(u.SkyLight, 800)
    if not level.save_current_level():
        raise RuntimeError('save failed')
u.log('DUNGEON_ASSETS_OK')
