"""脚のロール(ねじれ)を直すスクリプト
blender -b xxx.blend --python fix_leg_twist.py -- <出力先.blend> <アクション名...>
- 太もも(UpLeg): 向きはそのまま、すねが膝の曲がる面(ローカルYZ平面)に入るようにロールを決め直す
- すね(Leg): 向きはそのまま、ロールを0にする
- 足(Foot)・つま先(ToeBase): 元のワールドでの向きを保つ
"""
import bpy, sys, math
from mathutils import Matrix, Vector, Quaternion

argv = sys.argv[sys.argv.index('--') + 1:]
out_path = argv[0]
targets = argv[1:]

arm = bpy.data.objects['Armature']
scene = bpy.context.scene
P = 'mixamorig:'
SIDES = ['Left', 'Right']

def twist_deg(q):
    return math.degrees(2 * math.atan2(q.y, q.w))

def remove_twist(q):
    """回転をスイング(Y軸以外)とツイスト(Y軸)に分けて、スイングだけ返す"""
    q = q.normalized()
    t = Quaternion((q.w, 0.0, q.y, 0.0))
    if t.magnitude < 1e-6:
        return q
    t.normalize()
    return q @ t.inverted()

def frame_of(m):
    """4x4行列から X,Y,Z 軸と位置を取り出す"""
    return (m.col[0].xyz.normalized(), m.col[1].xyz.normalized(), m.col[2].xyz.normalized(), m.translation.copy())

def make_matrix(x, y, z, pos):
    m = Matrix.Identity(4)
    m.col[0].xyz = x
    m.col[1].xyz = y
    m.col[2].xyz = z
    m.translation = pos
    return m

def set_action(act):
    arm.animation_data.action = act
    try:
        if arm.animation_data.action_slot is None and len(act.slots) > 0:
            arm.animation_data.action_slot = act.slots[0]
    except AttributeError:
        pass

# ---- 正常なアニメーションから「膝が曲がる向き」の符号を調べる ----
def knee_sign(side):
    s = 0.0
    for name in ['Idle', 'WalkForward', 'Walk', 'Jab', 'Guard']:
        act = bpy.data.actions.get(name)
        if not act:
            continue
        set_action(act)
        f0, f1 = map(int, act.frame_range)
        for f in range(f0, f1 + 1, 3):
            scene.frame_set(f)
            up = arm.pose.bones[P + side + 'UpLeg'].matrix
            leg = arm.pose.bones[P + side + 'Leg'].matrix
            _, _, z, _ = frame_of(up)
            d = leg.col[1].xyz.normalized()
            s += d.dot(z)
    return 1.0 if s >= 0 else -1.0

signs = {side: knee_sign(side) for side in SIDES}
print('KNEE SIGN', signs)

def stats(vals):
    return f"{min(vals):.0f}/{sorted(vals)[len(vals)//2]:.0f}/{max(vals):.0f}"

for name in targets:
    act = bpy.data.actions.get(name)
    if not act:
        print('MISSING', name)
        continue
    set_action(act)
    f0, f1 = map(int, act.frame_range)

    # 1) 元のポーズ(アーマチュア空間の行列)を全フレーム分記録
    chain = []
    for side in SIDES:
        chain += [P + side + n for n in ('UpLeg', 'Leg', 'Foot', 'ToeBase')]
    orig = {}
    for f in range(f0, f1 + 1):
        scene.frame_set(f)
        orig[f] = {b: arm.pose.bones[b].matrix.copy() for b in chain if b in arm.pose.bones}

    before = {}
    after = {}
    prev_q = {}
    prev_x = {}
    for f in range(f0, f1 + 1):
        scene.frame_set(f)
        for side in SIDES:
            up_n, leg_n, foot_n, toe_n = (P + side + n for n in ('UpLeg', 'Leg', 'Foot', 'ToeBase'))
            pb_up, pb_leg = arm.pose.bones[up_n], arm.pose.bones[leg_n]
            before.setdefault(up_n, []).append(twist_deg(pb_up.rotation_quaternion.normalized()))
            before.setdefault(leg_n, []).append(twist_deg(pb_leg.rotation_quaternion.normalized()))

            # --- 太もも ---
            ux, uy, uz, upos = frame_of(orig[f][up_n])
            d = orig[f][leg_n].col[1].xyz.normalized()
            c = uy.cross(d)
            if c.length > 0.08:
                x = c.normalized()
                z = x.cross(uy).normalized()
                if d.dot(z) * signs[side] < 0:
                    x = -x
                    z = -z
                pb_up.matrix = make_matrix(x, uy, z, upos)
            else:
                # 脚がほぼまっすぐ: ロールを0にする
                pb_up.rotation_quaternion = remove_twist(pb_up.rotation_quaternion)
            bpy.context.view_layer.update()

            # --- すね: 向きは元のまま、ロールを0に ---
            pb_leg.matrix = orig[f][leg_n]
            bpy.context.view_layer.update()
            pb_leg.rotation_quaternion = remove_twist(pb_leg.rotation_quaternion)
            bpy.context.view_layer.update()

            # --- 足・つま先: 元のワールドの向きに戻す ---
            for n in (foot_n, toe_n):
                if n in arm.pose.bones:
                    arm.pose.bones[n].matrix = orig[f][n]
                    bpy.context.view_layer.update()

            # --- キーを打つ(クォータニオンの符号をそろえる) ---
            for n in (up_n, leg_n, foot_n, toe_n):
                if n not in arm.pose.bones:
                    continue
                pb = arm.pose.bones[n]
                q = pb.rotation_quaternion.normalized()
                if n in prev_q and q.dot(prev_q[n]) < 0:
                    q = -q
                pb.rotation_quaternion = q
                prev_q[n] = q.copy()
                pb.keyframe_insert('rotation_quaternion', frame=f, group=n)
            after.setdefault(up_n, []).append(twist_deg(pb_up.rotation_quaternion.normalized()))
            after.setdefault(leg_n, []).append(twist_deg(pb_leg.rotation_quaternion.normalized()))

    # 2) 確認: 足先の位置がずれていないか
    err = 0.0
    for f in range(f0, f1 + 1):
        scene.frame_set(f)
        for side in SIDES:
            for n in (P + side + 'Foot', P + side + 'ToeBase'):
                if n in arm.pose.bones:
                    a = arm.pose.bones[n].matrix
                    b = orig[f][n]
                    err = max(err, (a.translation - b.translation).length,
                              max((a.col[i].xyz - b.col[i].xyz).length for i in range(3)) * 100)
    wrap = lambda v: [((a + 180) % 360) - 180 for a in v]
    s = ' '.join(f"{k.split(':')[1][:8]}:{stats(wrap(before[k]))}->{stats(wrap(after[k]))}" for k in before)
    print(f"FIXED {name:16s} footErr={err:.3f}  {s}")

bpy.ops.wm.save_as_mainfile(filepath=out_path, copy=True)
print('SAVED', out_path)
