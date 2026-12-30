#include "common.h"
#ifdef PORT
#include <stdio.h>
#endif
#include "battle/btl_char_fx.h"

/*
 * Fighter effect requests, part 3: 0x1D1EC8..0x1D3B40.
 * Animation events of the fighter's model (BtlAnim_TestAttr), the per-frame passes the fighter manager calls, the
 * stage effect shared by the roster, and the partner object (a second character model attached to a fighter by the
 * object load job, fighter + 0x1330).
 */

extern void Vec4_Copy(Vec4 *dst, Vec4 *src);
extern f32 Vec3_Length(Vec4 *v);
extern f32 Mathf_Sin(f32 a);
extern f32 Mathf_Cos(f32 a);
extern f32 BtlUtil_WrapAngle(f32 a);
extern FxObj *BtlChar_GetObj(FxChr *chr);
extern FxPose *BtlChar_GetPos(FxChr *chr);
extern s32 BtlChar_TestFlag(FxChr *chr, s32 flag);
extern void BtlChar_SetFxBit(FxChr *chr, s32 bit);          /* set */
extern s32 BtlChar_TestFxBit(FxChr *chr, s32 bit);           /* test */
extern void BtlCharApi_GetNodePos(s32 objId, s32 part, Vec4 *out); /* world position of a model part */
extern void BtlCharSnd_PlayCommon(FxChr *chr, s32 sound);
extern void BtlObj_SetColorMode(FxObj *obj, s32 bit, s32 on);
extern void EftShotFx_Start(s32 objId, s32 kind);
extern void EftImpact_SpawnHit(FxPosArg *arg);
extern s32 *BtlMember_GetActive(FxChr *chr);
#ifdef PORT
extern s32 Port_SkinVoiceOf(s32 player, s32 chara); /* plat_mods.c (mi-version): the voice a fighter speaks with */
#endif
extern void BtlObj_SetEyeFrame(FxObj *obj, s32 arg);
extern s32 BtlObj_GetMouthMode(FxObj *obj);
extern void BtlObj_SetSubState(FxObj *obj, s32 state, s32 arg);
extern s32 BtlAnim_TestAttr(FxChr *chr, u64 mask);           /* animation event bits raised this frame */
extern s32 BtlAnim_GetId(FxChr *chr);                      /* the current animation number */
extern s32 BtlAnim_GetFlags(s32 anim);                        /* its attribute bits */
extern s32 BtlOpp_GetPlayer(FxChr *chr);                      /* the opponent's roster index */
extern s32 BtlAct_GetCurrent(FxChr *chr);
extern s32 BtlAct_IsTechniqueId(s32 action);
extern s32 BtlAct_GetCurrentClass(FxChr *chr);
extern void BtlAct_PushAngle(FxChr *chr, f32 yaw, f32 a, f32 b);
extern s32 BtlCharApi_IsInRushSequence(s32 objId);
extern s32 BtlCharApi_IsInSkill(s32 objId);
extern s32 BtlCharApi_HasWeaponOut(s32 objId);
extern s32 BtlAtk_GetId(FxChr *chr);
extern s32 BtlAtk_GetFlags(FxChr *chr);
extern s32 BtlAtk_GetHitSoundLevel(FxChr *chr);
extern s32 BtlSuper_GetFlagsA(FxChr *chr, s32 slot);
extern s32 BtlSkill_GetId(FxChr *chr, s32 slot);
extern s32 BtlChar_GetHitSoundLine(s32 kind);
extern s32 BtlObjAnim_GetEventArg(FxObj *obj, u64 mask);
extern s32 BtlObjAnim_MaskToNode(s32 bits);
extern s32 BtlObjAnim_QueryEvent(FxObj *obj, u64 a, s32 b, s32 c);
extern void BtlObj_GetNodeVelocity(FxObj *obj, s32 part, Vec4 *out);
extern void Mtx_MulVec4(Vec4 *out, void *mtx, Vec4 *in);
extern void EftSpdLine_SpawnPartStreaks(s32 objId, Vec4 *pos, s32 part);
extern s32 BtlChar_FrameMod(s32 n);
extern void BtlChar_Vibrate(FxChr *chr, f32 power, f32 seconds);
extern void BtlChar_SetHeldFlag(FxChr *chr, s32 flag);
extern void BtlChar_ClearFlag(FxChr *chr, s32 flag);
extern FxChr *BtlChar_Get(s32 i);
extern s32 BtlChar_IsFrozen(FxChr *chr);
extern void BtlChar_PlayVoice(FxChr *chr, s32 kind);
extern void ChrCam_AddShake(FxChr *chr, f32 strength, f32 time);
extern s32 BtlObjAnim_TestEvent(FxObj *obj, u64 mask);
extern void BtlCharSnd_RequestAt(Vec4 *pos, s32 kind, s32 id, f32 near, f32 far);
extern void BtlObjXf_Update(FxObj *obj);
extern void BtlObjAnim_PlayModel(FxObj *obj, s32 anim, s32 arg);
extern void BtlObj_SaveNodePositions(FxObj *obj, s32 arg);
extern void BtlObjAnim_SamplePose(FxObj *obj);
extern void BtlObjAnim_UpdateEvents(FxObj *obj);
extern void BtlObjPose_CalcMatrices(FxObj *obj);
extern void BtlObj_UpdateChains(FxObj *obj);
extern void BtlObj_CopyLipTables(FxObj *obj, FxObj *owner);
extern void BtlObj_AddPush(FxObj *obj, Vec4 *v, f32 arg);
extern void BtlObj_AddSway(FxObj *obj, f32 a, f32 b);
extern void StgTint_Start(s32 a, s32 b, f32 time);
extern void BtlChar_SpawnFxBits3C(FxChr *chr);
extern void BtlChar_SpawnFxBits0(FxChr *chr);
extern void BtlChar_SpawnHitFx(FxChr *chr);
extern s32 BtlChar_TestPrevFxBit(FxChr *chr, s32 bit);
extern s32 BtlChar_GetCount(void);
extern FxObj *BtlObj_Get(s32 id);
extern s32 BtlObj_Destroy(s32 id);
extern void BtlRes_Free(s32 number);
extern void Vec4_Scale(Vec4 *out, Vec4 *in, f32 s);
extern FxSave *gSaveData;

/*
 * Animation events 0x100 / 0x80 (light / heavy impact): flash at the event's model part and camera shake (only while
 * the object is drawn), sound, and voice kind 1 for the fighter that takes the blow (animation flag 0x10 picks which
 * of the two; not when the other has flag 0x13B or the speaker is frozen).
 * `work` is the alternate sound and later the fighter that speaks: only one variable for both gives the original's
 * register assignment (s1 before the flag in s2).
 */
void BtlFx_HandleImpactEvents(FxChr *chr) {
    FxPosArg arg;
    f32 time = 0.0f;
    s32 work = 0; /* the alternate sound, then the fighter that speaks: one variable in the original (see below) */
    s32 on = 0;
    s32 kind = 0;
    s32 altKind = 0;
    s32 mask = 0;
    s32 sound = 0;
    f32 strength = time;
    FxObj *obj = BtlChar_GetObj(chr);
    FxChr *other;
    s32 ok;

    if (BtlAnim_TestAttr(chr, 0x100)) {
        kind = 0xF;
        if (BtlAct_GetCurrentClass(chr) < 0) {
            kind = 0;
        }
        strength = 5.0f;
        sound = BtlChar_FrameMod(2) + 2;
        time = 0.1f;
        on = 1;
        mask = 0x100;
        altKind = 9;
        work = 0x4D;
    }
    if (BtlAnim_TestAttr(chr, 0x80)) {
        kind = 3;
        if (!(BtlAct_GetCurrentClass(chr) < 0)) {
            kind = 0x10;
        }
        strength = 10.0f;
        time = 0.2f;
        on = 1;
        mask = 0x80;
        altKind = 0xA;
        sound = 0x49;
        work = 0x36;
    }
    if (on) {
        if (!BtlCharApi_IsInRushSequence(chr->objId) && BtlCharApi_HasWeaponOut(chr->objId)) {
            sound = work;
            kind = altKind;
        }
        if (obj->flags & 2) {
            if (!BtlAnim_TestAttr(chr, 0x8000000)) {
                BtlCharApi_GetNodePos(chr->objId, BtlObjAnim_MaskToNode(BtlObjAnim_GetEventArg(obj, mask)), &arg.pos);
                arg.pos.w = 1.0f;
                arg.pos2.x = Mathf_Sin(BtlChar_GetPos(chr)->rot.y);
                arg.pos2.y = 0.0f;
                arg.pos2.z = Mathf_Cos(BtlChar_GetPos(chr)->rot.y);
                arg.kind = kind;
                arg.objId = chr->objId;
                arg.pos2.w = 0.0f;
                arg.unk28 = 0;
                EftImpact_SpawnHit(&arg);
            }
            ChrCam_AddShake(chr, strength, time);
        }
        BtlCharSnd_PlayCommon(chr, sound);
        if (BtlAnim_GetFlags(BtlAnim_GetId(chr)) & 0x10) {
            work = (s32)chr;
            other = BtlChar_Get(BtlOpp_GetPlayer((FxChr *)work));
        } else {
            other = chr;
            work = (s32)BtlChar_Get(BtlOpp_GetPlayer(other));
        }
        ok = !BtlChar_TestFlag(other, 0x13B);
        if (BtlChar_IsFrozen((FxChr *)work)) {
            ok = 0;
        }
        if (ok) {
            BtlChar_PlayVoice((FxChr *)work, 1);
        }
    }
}

/* Animation event 1: raises request 0x1B when the current technique has attribute 0x80000 and the event value is 1. */
void BtlFx_HandleEvent1(FxChr *chr) {
    FxObj *obj = BtlChar_GetObj(chr);

    if (BtlAnim_TestAttr(chr, 1)) {
        if (BtlAtk_GetId(chr) != -1) {
            if (BtlAtk_GetFlags(chr) & 0x80000) {
                if (BtlObjAnim_QueryEvent(obj, 1, 0, 5) == 1) {
                    BtlChar_SetFxBit(chr, 0x1B);
                }
            }
        }
    }
}

/* Animation events 0x2000000 / 0x4000000: set / clear fighter flag 0x30. */
void BtlFx_HandleFlag30Events(FxChr *chr) {
    if (BtlAnim_TestAttr(chr, 0x2000000)) {
        BtlChar_SetHeldFlag(chr, 0x30);
    }
    if (BtlAnim_TestAttr(chr, 0x4000000)) {
        BtlChar_ClearFlag(chr, 0x30);
    }
}

/* Animation event 2: the swing sound of the current attack (not with flag 0x91, nor with 0x60 unless 0x5C). */
void BtlFx_PlaySwingSound(FxChr *chr) {
    s32 sound;

    if (!BtlChar_TestFlag(chr, 0x91)) {
        if (BtlAnim_TestAttr(chr, 2)) {
            if (!BtlChar_TestFlag(chr, 0x60) || BtlChar_TestFlag(chr, 0x5C)) {
                sound = BtlChar_GetHitSoundLine(BtlAtk_GetHitSoundLevel(chr));
                if (sound >= 0) {
                    BtlCharSnd_PlayCommon(chr, sound);
                }
            }
        }
    }
}

/* Animation event 8: effect 0x15F3D8 at each model part named by the event's value bits (19 of them). */
void BtlFx_SpawnPartFxEvent8(FxChr *chr) {
    Vec4 pos;
    FxObj *obj = BtlChar_GetObj(chr);
    s32 bits;
    s32 i;
    s32 part;
    s32 bit;

    if (BtlAnim_TestAttr(chr, 8)) {
        bits = BtlObjAnim_GetEventArg(obj, 8);
        for (i = 0; i < 0x13; i++) {
            bit = bits & (1U << i);
            if (bit != 0) {
                part = BtlObjAnim_MaskToNode(bit);
                BtlObj_GetNodeVelocity(obj, part, &pos);
                pos.w = 0.0f;
                Mtx_MulVec4(&pos, obj->mtx, &pos);
                EftSpdLine_SpawnPartStreaks(chr->objId, &pos, part);
            }
        }
    }
}

/* Animation event 0x1000000: effect 0xC at each model part named by the event's value bits, with sound 0x4B. */
void BtlFx_SpawnPartFlashes(FxChr *chr) {
    FxPosArg arg;
    FxObj *obj = BtlChar_GetObj(chr);
    s32 bits;
    s32 i;
    s32 bit;

    if (BtlAnim_TestAttr(chr, 0x1000000)) {
        bits = BtlObjAnim_GetEventArg(obj, 0x1000000);
        if (bits != 0) {
            arg.pos2.x = Mathf_Sin(BtlChar_GetPos(chr)->rot.y);
            arg.pos2.y = 0.0f;
            arg.pos2.z = Mathf_Cos(BtlChar_GetPos(chr)->rot.y);
            arg.kind = 0xC;
            arg.objId = chr->objId;
            arg.pos2.w = 0.0f;
            arg.unk28 = 0;
            for (i = 0; i < 0x20; i++) {
                bit = bits & (1U << i);
                if (bit != 0) {
                    BtlCharApi_GetNodePos(chr->objId, BtlObjAnim_MaskToNode(bit), &arg.pos);
                    arg.pos.w = 1.0f;
                    EftImpact_SpawnHit(&arg);
                }
            }
            BtlCharSnd_PlayCommon(chr, 0x4B);
        }
    }
}

/*
 * Animation event 0x400 in a damage action (not with class attribute 0x1000000): sets flag 0x9F, and while that flag
 * lasts pushes the fighter, and its partner object, backwards (yaw + pi, speed 1, 5). Not void in the original.
 */
s32 BtlFx_PushBackOnEvent400(FxChr *chr) {
    if (BtlAct_IsTechniqueId(BtlAct_GetCurrent(chr))) {
        if (BtlCharApi_IsInRushSequence(chr->objId)) {
            if (!(BtlSuper_GetFlagsA(chr, BtlAct_GetCurrentClass(chr)) & 0x1000000)) {
                if (BtlAnim_TestAttr(chr, 0x400)) {
                    BtlChar_SetHeldFlag(chr, 0x9F);
                }
                if (BtlChar_TestFlag(chr, 0x9F)) {
                    BtlAct_PushAngle(chr, BtlUtil_WrapAngle(BtlChar_GetPos(chr)->rot.y + 3.14159265f), 1.0f, 5.0f);
                    if (BtlPartner_IsActive(chr)) {
                        BtlPartner_PushAngle(chr, BtlUtil_WrapAngle(BtlChar_GetPos(chr)->rot.y + 3.14159265f), 1.0f, 5.0f);
                    }
                }
            }
        }
    }
}

/* Animation event 0x400 in a technique of class 0x18: sets object mask bit 2. Not void in the original (no tail call). */
s32 BtlFx_SetObjMaskOnEvent400(FxChr *chr) {
    FxObj *obj = BtlChar_GetObj(chr);

    if (BtlCharApi_IsInSkill(chr->objId)) {
        if (BtlSkill_GetId(chr, BtlAct_GetCurrentClass(chr)) == 0x18) {
            if (BtlAnim_TestAttr(chr, 0x400)) {
                BtlObj_SetColorMode(obj, 2, 1);
            }
        }
    }
}

static inline void Fx_ShakeCam(FxChr *chr, f32 strength) {
    ChrCam_AddShake(chr, strength, 0.3f);
}

/* Animation event bit 46: camera shake 3.0 for 0.3 s. */
void BtlFx_ShakeCamOnEvent(FxChr *chr) {
    if (BtlAnim_TestAttr(chr, 0x400000000000)) {
        Fx_ShakeCam(chr, 3.0f);
    }
}

static inline void Fx_Vibrate(FxChr *chr, f32 power) {
    BtlChar_Vibrate(chr, power, 0.2f);
}

/* Animation event bit 45: pad vibration 1.0 for 0.2 s. */
void BtlFx_VibrateOnEvent(FxChr *chr) {
    if (BtlAnim_TestAttr(chr, 0x200000000000)) {
        Fx_Vibrate(chr, 1.0f);
    }
}

/* Object animation events: bit 42 spawns effect 0 of module 0x180A00; 0x20 / 0x40 and bits 43 / 44 set / clear object flags 0x20 and 0x40. */
void BtlFxObj_HandleFlagEvents(FxObj *obj) {
    if (BtlObjAnim_TestEvent(obj, 0x40000000000)) {
        EftShotFx_Start(obj->id, 0);
    }
    if (BtlObjAnim_TestEvent(obj, 0x20)) {
        obj->flags |= 0x20;
    }
    if (BtlObjAnim_TestEvent(obj, 0x40)) {
        obj->flags &= ~0x20;
    }
    if (BtlObjAnim_TestEvent(obj, 0x80000000000)) {
        obj->flags |= 0x40;
    }
    if (BtlObjAnim_TestEvent(obj, 0x100000000000)) {
        obj->flags &= ~0x40;
    }
}

/* Object animation events that are sounds, played at model part 3 (audible from 200 to 1500 units). */
void BtlFxObj_PlayEventSounds(FxObj *obj) {
    Vec4 pos;
    s32 id;

    BtlCharApi_GetNodePos(obj->id, 3, &pos);
    if (BtlObjAnim_TestEvent(obj, 0x10)) {
        BtlCharSnd_RequestAt(&pos, 0, BtlChar_FrameMod(3) + 0x28, 200.0f, 1500.0f);
    }
    if (BtlObjAnim_TestEvent(obj, 0x10000000)) {
        BtlCharSnd_RequestAt(&pos, 0, 0x1E, 200.0f, 1500.0f);
    }
    if (BtlObjAnim_TestEvent(obj, 0x20000000)) {
        BtlCharSnd_RequestAt(&pos, 0, BtlChar_FrameMod(2), 200.0f, 1500.0f);
    }
    if (BtlObjAnim_TestEvent(obj, 0x40000000)) {
        BtlCharSnd_RequestAt(&pos, 0, BtlChar_FrameMod(3) + 6, 200.0f, 1500.0f);
    }
    if (BtlObjAnim_TestEvent(obj, 0x800000000)) {
        BtlCharSnd_RequestAt(&pos, 0, 0x20, 200.0f, 1500.0f);
    }
    if (BtlObjAnim_TestEvent(obj, 0x1000000000)) {
        BtlCharSnd_RequestAt(&pos, 0, 0x4D, 200.0f, 1500.0f);
    }
    if (BtlObjAnim_TestEvent(obj, 0x2000000000)) {
        BtlCharSnd_RequestAt(&pos, 0, 0x25, 200.0f, 1500.0f);
    }
    if (BtlObjAnim_TestEvent(obj, 0x4000000000)) {
        id = 0x33;
        if (obj->action != NULL) {
            if (obj->action->attr & 0x8000) {
                id = 0xB;
            }
        }
        BtlCharSnd_RequestAt(&pos, 0, id, 200.0f, 1500.0f);
    }
    if (BtlObjAnim_TestEvent(obj, 0x10000000000)) {
        BtlCharSnd_RequestAt(&pos, 0, 0x30, 200.0f, 1500.0f);
    }
    if (BtlObjAnim_TestEvent(obj, 0x20000000000)) {
        BtlCharSnd_RequestAt(&pos, 4, 0x8D3B, 200.0f, 1500.0f);
    }
    if (BtlObjAnim_TestEvent(obj, 0x80000000000000)) {
        BtlCharSnd_RequestAt(&pos, 4, 0x8D3D, 200.0f, 1500.0f);
    }
    if (BtlObjAnim_TestEvent(obj, 0x800000000000)) {
        BtlCharSnd_RequestAt(&pos, 0, 0x48, 200.0f, 1500.0f);
    }
    if (BtlObjAnim_TestEvent(obj, 0x1000000000000)) {
        BtlCharSnd_RequestAt(&pos, 0, 0x12, 200.0f, 1500.0f);
    }
    if (BtlObjAnim_TestEvent(obj, 0x2000000000000)) {
        BtlCharSnd_RequestAt(&pos, 0, 0x18, 200.0f, 1500.0f);
    }
    if (BtlObjAnim_TestEvent(obj, 0x4000000000000)) {
        BtlCharSnd_RequestAt(&pos, 0, 0x2C, 200.0f, 1500.0f);
    }
    if (BtlObjAnim_TestEvent(obj, 0x8000000000000)) {
        BtlCharSnd_RequestAt(&pos, 0, 0x1F, 200.0f, 1500.0f);
    }
    if (BtlObjAnim_TestEvent(obj, 0x10000000000000)) {
        BtlCharSnd_RequestAt(&pos, 0, 0x31, 200.0f, 1500.0f);
    }
    if (BtlObjAnim_TestEvent(obj, 0x20000000000000)) {
        BtlCharSnd_RequestAt(&pos, 0, BtlChar_FrameMod(2) + 4, 200.0f, 1500.0f);
    }
    if (BtlObjAnim_TestEvent(obj, 0x80000000)) {
        BtlCharSnd_RequestAt(&pos, 1, BtlChar_FrameMod(2), 200.0f, 1500.0f);
    }
}

/* Object animation events bits 56..60: face sub-states 9..11, command 2, and "back to sub-state 0, then command 9". */
void BtlFxObj_HandleSubStateEvents(FxObj *obj) {
    if (BtlObjAnim_TestEvent(obj, 0x100000000000000)) {
        BtlObj_SetSubState(obj, 9, 0);
    }
    if (BtlObjAnim_TestEvent(obj, 0x200000000000000)) {
        BtlObj_SetSubState(obj, 0xA, 0);
    }
    if (BtlObjAnim_TestEvent(obj, 0x400000000000000)) {
        BtlObj_SetSubState(obj, 0xB, 0);
    }
    if (BtlObjAnim_TestEvent(obj, 0x800000000000000)) {
        BtlObj_SetEyeFrame(obj, 2);
    }
    if (BtlObjAnim_TestEvent(obj, 0x1000000000000000)) {
        switch (BtlObj_GetMouthMode(obj)) {
        case 9:
        case 10:
        case 11:
        case 12:
            BtlObj_SetSubState(obj, 0, 0);
            break;
        }
        BtlObj_SetEyeFrame(obj, 9);
    }
}

/* Manager pass (action stage): the object events of the fighter's own model. */
void BtlFx_UpdateObjEvents(FxChr *chr) {
    BtlFxObj_HandleSubStateEvents(BtlChar_GetObj(chr));
#ifdef PORT
    { /* mi-version: skill flag 0x20000000 = the angry face (mouth sets 5 and 7) stays while the skill's state lasts */
        extern void BtlObj_HoldFace(FxObj *obj, s32 side, s32 on);
        extern u32 BtlSkill_GetFlags(FxChr *chr, s32 slot);

        if (chr->player >= 0 && chr->player < 2) {
            BtlObj_HoldFace(BtlChar_GetObj(chr), chr->player,
                            BtlChar_TestFlag(chr, 0x98) &&
                                ((BtlSkill_GetFlags(chr, 0) | BtlSkill_GetFlags(chr, 1)) & 0x20000000) != 0);
        }
    }
#endif
}

/* Manager pass (camera stage): every effect request and animation event of the fighter, in a fixed order. */
void BtlFx_UpdateAll(FxChr *chr) {
    FxObj *obj = BtlChar_GetObj(chr);
    extern void Heap_TagCheck(s32 phase);

    BtlFx_UpdateAura(chr);
    Heap_TagCheck(300+chr->player);
    BtlFx_UpdateChargeFx(chr);
    Heap_TagCheck(310+chr->player);
    BtlChar_SpawnFxBits3C(chr);
    Heap_TagCheck(320+chr->player);
    BtlFx_FireKiBlast(chr);
    Heap_TagCheck(330+chr->player);
    BtlFx_SpawnHitSparkReq17(chr);
    Heap_TagCheck(340+chr->player);
    BtlChar_SpawnFxBits0(chr);
    Heap_TagCheck(350+chr->player);
    BtlFx_UpdateObjFlagReq3(chr);
    Heap_TagCheck(360+chr->player);
    BtlFx_HandleImpactEvents(chr);
    Heap_TagCheck(370+chr->player);
    BtlFx_HandleFlag30Events(chr);
#ifdef PORT
    {
        extern void BtlThrow_BreakStage(FxChr *chr);
        BtlThrow_BreakStage(chr);
    }
#endif
    Heap_TagCheck(380+chr->player);
    BtlFx_PlaySwingSound(chr);
    Heap_TagCheck(390+chr->player);
    BtlFxObj_HandleFlagEvents(obj);
    Heap_TagCheck(400+chr->player);
    BtlFxObj_PlayEventSounds(obj);
    Heap_TagCheck(410+chr->player);
    BtlFx_UpdatePowerUpLook(chr);
    Heap_TagCheck(420+chr->player);
    BtlFx_SpawnReq6(chr);
    Heap_TagCheck(430+chr->player);
    BtlFx_UpdateScreenFilter(chr);
#ifdef PORT
    {
        extern void BtlNegative_Update(FxChr *chr); /* mi-version */
        BtlNegative_Update(chr);
    }
#endif
    Heap_TagCheck(440+chr->player);
    BtlFx_SpawnBurstReqC(chr);
    Heap_TagCheck(450+chr->player);
    BtlFx_SpawnPartFxEvent8(chr);
    Heap_TagCheck(460+chr->player);
    BtlFx_SpawnFastMoveFx(chr);
    Heap_TagCheck(470+chr->player);
    BtlFx_SpawnSpeedLines(chr);
    Heap_TagCheck(480+chr->player);
    BtlFx_SpawnReq18(chr);
    Heap_TagCheck(490+chr->player);
    BtlFx_UpdateGroundFx(chr);
    Heap_TagCheck(500+chr->player);
    BtlFx_UpdateWaterFx(chr);
    Heap_TagCheck(510+chr->player);
    BtlFx_UpdateAimedFxReq28(chr);
    Heap_TagCheck(520+chr->player);
    BtlFx_UpdateReq1A(chr);
    Heap_TagCheck(530+chr->player);
    BtlFx_UpdateReq38(chr);
    Heap_TagCheck(540+chr->player);
    BtlFx_TriggerObjReq1E(chr);
    Heap_TagCheck(550+chr->player);
    BtlFx_TriggerObjReq1F(chr);
    Heap_TagCheck(560+chr->player);
    BtlFx_SpawnFlashReq2B(chr);
    Heap_TagCheck(570+chr->player);
    BtlFx_UpdateObjCmdFlag137(chr);
    Heap_TagCheck(580+chr->player);
    BtlFx_UpdateSubStateFlag96(chr);
    Heap_TagCheck(590+chr->player);
    BtlFx_UpdateObjFlag80(chr);
    Heap_TagCheck(600+chr->player);
    BtlFx_SpawnPartFlashes(chr);
    Heap_TagCheck(610+chr->player);
    BtlFx_PushBackOnEvent400(chr);
    Heap_TagCheck(620+chr->player);
    BtlFx_SetObjMaskOnEvent400(chr);
    Heap_TagCheck(630+chr->player);
    BtlFx_ShakeCamOnEvent(chr);
    Heap_TagCheck(640+chr->player);
    BtlFx_VibrateOnEvent(chr);
    Heap_TagCheck(650+chr->player);
    BtlFx_UpdateCharaFx(chr);
    Heap_TagCheck(660+chr->player);
}

/* Manager pass (stage 10, after hit detection): the requests raised by hits. */
void BtlFx_UpdateAfterHits(FxChr *chr) {
    BtlFx_TriggerObjReq1D(chr);
    BtlFx_HandleEvent1(chr);
    BtlChar_SpawnHitFx(chr);
    BtlFx_SpawnFlashReq20(chr);
    BtlFx_SpawnClashFlash(chr);
}

/* Manager pass (after the effect scene and the fighter camera): requests 0x37 and 0x2E. */
void BtlFx_UpdatePostScene(FxChr *chr) {
    BtlFx_SpawnReq37(chr);
    BtlFx_SpawnFlashReq2E(chr);
}

/* Manager pass (end of frame): the camera-trace object flag. */
void BtlFx_UpdateLate(FxChr *chr) {
    BtlFx_UpdateOccludedFlag(chr);
}

/* Turns requests 0x10 / 0x11 into request 0x12 (the stage effect of BtlFx_UpdateStageFx), and drops flag 0x12E when 0x11 ends. */
void BtlFx_UpdateStageFxRequest(FxChr *chr) {
    s32 on;

    if (BtlChar_TestFxBit(chr, 0x10)) {
        on = 0;
        if (!BtlAct_IsTechniqueId(BtlAct_GetCurrent(chr)) || BtlSuper_GetFlagsA(chr, BtlAct_GetCurrentClass(chr)) >= 0) {
            on = 1;
        }
        if (on) {
            BtlChar_SetFxBit(chr, 0x12);
        }
    }
    if (BtlChar_TestFxBit(chr, 0x11)) {
        if (BtlAnim_TestAttr(chr, 0x200)) {
            BtlChar_SetHeldFlag(chr, 0x12E);
        }
        if (BtlChar_TestFlag(chr, 0x12E)) {
            BtlChar_SetFxBit(chr, 0x12);
        }
    } else {
        BtlChar_ClearFlag(chr, 0x12E);
    }
}

/* Roster pass: starts the stage effect 0x247AF8 when any fighter raises request 0x12, and ends it when none does. */
void BtlFx_UpdateStageFx(void) {
    s32 i;
    s32 prev = 0;
    s32 now = 0;
    FxChr *chr;

    for (i = 0; i < BtlChar_GetCount(); i++) {
        BtlFx_UpdateStageFxRequest(BtlChar_Get(i));
    }
    for (i = 0; i < BtlChar_GetCount(); i++) {
        chr = BtlChar_Get(i);
        now |= BtlChar_TestFxBit(chr, 0x12);
        prev |= BtlChar_TestPrevFxBit(chr, 0x12);
    }
    if (now && !prev) {
        StgTint_Start(0, 0, 0.2f);
    }
    if (!now && prev) {
        StgTint_Start(0, 1, 0.2f);
    }
}

/* Manager step between the roster passes. */
void BtlFx_UpdateRoster(void) {
    BtlFx_UpdateStageFx();
}

/* Places an object at a position and rotation. */
void BtlFxObj_Place(FxObj *obj, Vec4 *pos, Vec4 *rot) {
    Vec4_Copy(&obj->pos, pos);
    Vec4_Copy(&obj->rot, rot);
    BtlObjXf_Update(obj);
}

/*
 * The partner object's animation events: shown / hidden (0x4000000 / 0x2000000), impact flash with the opponent's
 * voice kind 1, the object sounds, and voice lines (sound kind 7, id = base + chara * 100 + line, base 0x8D4E or
 * 0xCC32 with the alternate voices): lines 0x5F..0x62 of the partner's character under fighter flags 0x130 / 0x131,
 * lines 0x57 / 0x59 / 0x5B (+1) of the fighter's character by technique class 2 / 3 / 4. Each line also sets the
 * partner's sub-state 2 to the line number.
 */
void BtlPartner_HandleEvents(FxObj *obj, FxChr *chr) {
    Vec4 pos;
    FxPosArg arg;
    s32 on;
    s32 mask;
    s32 kind;
    s32 sound;
    s32 voiceChara;
    s32 voiceActive;

    BtlCharApi_GetNodePos(obj->id, 3, &pos);
    if (BtlObjAnim_TestEvent(obj, 0x2000000)) {
        obj->flags &= ~2;
    }
    if (BtlObjAnim_TestEvent(obj, 0x4000000)) {
        obj->flags |= 2;
    }
    on = 0;
    mask = 0;
    kind = 0;
    sound = 0;
    if (BtlObjAnim_TestEvent(obj, 0x100)) {
        on = 1;
        mask = 0x100;
        sound = BtlChar_FrameMod(2) + 2;
        kind = 0xF;
    }
    if (BtlObjAnim_TestEvent(obj, 0x80)) {
        on = 1;
        mask = 0x80;
        kind = 0x10;
        sound = 0x49;
    }
    if (on) {
        BtlCharApi_GetNodePos(obj->id, BtlObjAnim_MaskToNode(BtlObjAnim_GetEventArg(obj, mask)), &arg.pos);
        arg.pos.w = 1.0f;
        arg.pos2.x = Mathf_Sin(obj->rot.y);
        arg.pos2.y = 0.0f;
        arg.pos2.z = Mathf_Cos(obj->rot.y);
        arg.kind = kind;
        arg.objId = obj->id;
        arg.pos2.w = 0.0f;
        arg.unk28 = 0;
        EftImpact_SpawnHit(&arg);
        BtlCharSnd_RequestAt(&pos, 0, sound, 200.0f, 1500.0f);
        BtlChar_PlayVoice(BtlChar_Get(BtlOpp_GetPlayer(chr)), 1);
    }
    BtlFxObj_HandleFlagEvents(obj);
    BtlFxObj_PlayEventSounds(obj);
#ifdef PORT
    /* BT4's streamed character voices no longer use the BT3 archive ranges. */
    { extern s32 Voice_CharaFile(s32,s32);sound=Voice_CharaFile(0,0); }
#else
    sound = 0xCC32;
    if (!(gSaveData->flags & 1)) {
        sound = 0x8D4E;
    }
#endif
#ifdef PORT
    /* (mi-version) a new fighter's own voice: these lines are asked for by file number, so the character goes through
       Port_SkinVoiceOf as in Voice_PlayCharaEx (else a new fighter spoke them with its template's lines of the disc) */
    voiceChara = Port_SkinVoiceOf(chr->player & 1, obj->chara);
    voiceActive = Port_SkinVoiceOf(chr->player & 1, *BtlMember_GetActive(chr));
#else
    voiceChara = obj->chara;
    voiceActive = *BtlMember_GetActive(chr);
#endif
    kind = -1;
    mask = -1;
    on = -1;
    if (BtlChar_TestFlag(chr, 0x130)) {
        mask = 0x5F;
        if (!BtlObjAnim_TestEvent(obj, 0x8000)) {
            mask = on;
        }
        if (BtlObjAnim_TestEvent(obj, 0x8000000000)) {
            mask = 0x60;
        }
        if (BtlObjAnim_TestEvent(obj, 0x20000)) {
            mask = 0x61;
        }
    }
    if (BtlChar_TestFlag(chr, 0x131)) {
        if (BtlObjAnim_TestEvent(obj, 0x8000008000)) {
            kind = 0x62;
            mask = 0x62;
        }
    }
    if (kind >= 0) {
        BtlCharSnd_RequestAt(&pos, 7, sound + voiceChara * 100 + kind, 200.0f, 1500.0f);
    }
    if (mask >= 0) {
        BtlObj_SetSubState(obj, 2, mask);
    }
    switch (BtlAct_GetCurrentClass(chr)) {
    case 2:
        on = 0x57;
        break;
    case 3:
        on = 0x59;
        break;
    case 4:
        on = 0x5B;
        break;
    }
    if (on >= 0) {
        if (BtlObjAnim_TestEvent(obj, 0x8000)) {
            BtlCharSnd_RequestAt(&pos, 7, sound + voiceActive * 100 + on, 200.0f, 1500.0f);
            BtlObj_SetSubState(obj, 2, on);
        }
        if (BtlObjAnim_TestEvent(obj, 0x8000000000)) {
            BtlCharSnd_RequestAt(&pos, 7, sound + (on + voiceActive * 100) + 1, 200.0f, 1500.0f);
            BtlObj_SetSubState(obj, 2, on + 1);
        }
    }
}

/* Whether the fighter has a partner object. */
s32 BtlPartner_IsActive(FxChr *chr) {
    return chr->partner.active;
}

/* Attaches a partner object (resource slot and battle object) unless one is attached already. */
void BtlPartner_Attach(FxChr *chr, s32 res, s32 objId) {
    FxPartner *p = &chr->partner;

    if (!p->active) {
        p->res = res;
        p->objId = objId;
        p->active = 1;
    }
}

#ifdef PORT
/*
 * Rush clash (actions 0xFA / 0xFC) with a partner (mi-version, clash_partner= in a new fighter's mod.txt): another
 * model trades the blows while the fighter plays its own 0x173 .. 0x175. The model's file (one for each partner of the
 * side's members and of the forms they can take) is read with the battle's first load and stays in memory; its object
 * only exists during the clash. Its motions are the model's own:
 * 0 / 1 = the blows on side 1 / 2 (looped), 2 = the winning blow. Not in TAG battles (object slots).
 * The same partner throws the opponent once a grab has connected (action 0xB7) if its model has motions 3 / 4: they
 * follow the fighter's own 0x96 / 0x98 frame by frame (the opponent hangs on the fighter's node 52).
 */
#define CLASH_KEPT 16 /* partners per side, for its whole team and every form (in slots of their own: BtlRes_RequestKept) */
static s32 sClashRes[2][CLASH_KEPT] = {{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}};  /* resource slot */
static s32 sClashFile[2][CLASH_KEPT] = {{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}}; /* the model file in it */
static s32 sThrowMotion[2] = {-1, -1}; /* the throw motion being played, -1 = none */

static s32 clashPartnerKept(s32 side, s32 res) {
    s32 i;

    for (i = 0; i < CLASH_KEPT; i++) {
        if (res >= 0 && res == sClashRes[side][i]) {
            return 1;
        }
    }
    return 0;
}

s32 BtlClashPartner_IsKept(s32 res) {
    return clashPartnerKept(0, res) || clashPartnerKept(1, res);
}

static s32 clashPartnerFileRes(s32 side, s32 file);

/* The resource slot with the partner of the side's fighter in `costume`, -1 none. */
static s32 clashPartnerRes(s32 side, s32 costume) {
    extern int Port_SkinClashPartnerFile(int code);

    return clashPartnerFileRes(side, Port_SkinClashPartnerFile(costume));
}

static s32 clashPartnerFileRes(s32 side, s32 file) {
    s32 i;

    for (i = 0; i < CLASH_KEPT; i++) {
        if (file >= 0 && sClashRes[side][i] >= 0 && sClashFile[side][i] == file) {
            return sClashRes[side][i];
        }
    }
    return -1;
}

static void clashPartnerLoadFile(s32 side, s32 file) {
    extern s32 BtlRes_RequestKept(s32 model);
    s32 i;

    if (file < 0 || clashPartnerFileRes(side, file) >= 0) {
        return;
    }
    for (i = 0; i < CLASH_KEPT; i++) {
        if (sClashRes[side][i] < 0) {
            sClashFile[side][i] = file;
            sClashRes[side][i] = BtlRes_RequestKept(file);
            return;
        }
    }
    printf("bt4: partner model %x of side %d left out: no room\n", file, side + 1);
}

/*
 * What a new fighter leaves where it teleports from (mi-version; vanish_partner=, vanish_log=, vanish_smoke=,
 * vanish_flash=, vanish_sound= and vanish_evade= in its mod.txt; the drawings are in eft_t_c.c). The model is an after-image: it
 * appears when the fighter is no longer seen there, in the pose it had, see-through, and fades. Its model needs the
 * fighter's nodes and a motion 0. Not in TAG battles (object slots): there, only the log, smoke and sound.
 */
#define VANISH_KEPT 2  /* models, for both sides */
#define VANISH_WAIT 12 /* frames until it appears if the fighter is still seen there */
#define IMAGE_WAIT 24  /* (an after-image does not appear over the fighter: after this, not at all) */
#define IMAGE_FIX 96   /* how much of it at first, of 128 */
extern s32 gObjGhost[16];
static s32 sVanishRes[VANISH_KEPT] = {-1, -1};
static s32 sVanishFile[VANISH_KEPT] = {-1, -1};
static struct {
    s32 state; /* 0 nothing, 1 waits for the fighter to go, 2 the after-image is there */
    s32 res, id, frames, ticks; /* (ticks: how long it is seen, vanish_image=) */
    void *obj;
    Vec4 pos, rot;
} sVanish[2];
#define FLASH_WAIT 60 /* frames it can take to appear */
#define VANISH_ACTORS 8 /* fighters on the stage, TAG battles too */
static struct {
    s32 frames, hidden, rgb;
    Vec4 from;
} sFlash[VANISH_ACTORS];
static struct {
    s32 frames; /* it waits for the fighter to go, 0 = nothing */
    f32 ground;
    Vec4 feet;
} sLog[VANISH_ACTORS];

static void vanishLoad(s32 costume) {
    extern int Port_SkinVanishFile(int code);
    extern void Port_SkinVanishSound(int code, int level, int pan);
    extern s32 BtlRes_RequestKept(s32 model);
    s32 file = Port_SkinVanishFile(costume);
    s32 i;

    Port_SkinVanishSound(costume, -1, 0);
    for (i = 0; file >= 0 && i < VANISH_KEPT; i++) {
        if (sVanishFile[i] == file) {
            return;
        }
        if (sVanishFile[i] < 0) {
            sVanishFile[i] = file;
            sVanishRes[i] = BtlRes_RequestKept(file);
            return;
        }
    }
}

static void clashPartnerLoad(s32 side, s32 costume) {
    extern int Port_SkinClashPartnerFile(int code), Port_SkinChargePartnerFile(int code, int n);
    s32 n;

    clashPartnerLoadFile(side, Port_SkinClashPartnerFile(costume));
    for (n = 0; n < 3; n++) {
        clashPartnerLoadFile(side, Port_SkinChargePartnerFile(costume, n));
    }
}

/* mi-version: negative1..3= of the fighter's mod.txt: frames left of the negative picture each side has asked for. */
static s32 sNegative[2] = {0, 0};

void BtlClashPartner_Preload(void) {
    extern s32 TagBattle_Active(void), BattleSide_GetStartCostume(s32 side), Port_SkinReachable(s32 skin, s32 *out, s32 max);
    extern s32 BattleSide_GetMemberCount(s32 side), BattleSide_GetMemberCostume(s32 side, s32 idx);
    s32 side, i, k, n, code, forms[8];

    for (i = 0; i < VANISH_KEPT; i++) {
        sVanishRes[i] = -1;
        sVanishFile[i] = -1;
        sVanish[i].state = 0;
    }
    for (i = 0; i < 16; i++) {
        gObjGhost[i] = 0;
    }
    for (i = 0; i < VANISH_ACTORS; i++) {
        sFlash[i].frames = 0;
        sLog[i].frames = 0;
    }
    sNegative[0] = sNegative[1] = 0;
    for (side = 0; side < 2; side++) {
        for (i = 0; i < CLASH_KEPT; i++) {
            sClashRes[side][i] = -1;
            sClashFile[side][i] = -1;
        }
        if (TagBattle_Active()) {
            continue;
        }
        clashPartnerLoad(side, BattleSide_GetStartCostume(side));
        vanishLoad(BattleSide_GetStartCostume(side));
        for (i = 0; i < BattleSide_GetMemberCount(side) && i < 5; i++) {
            clashPartnerLoad(side, BattleSide_GetMemberCostume(side, i));
            vanishLoad(BattleSide_GetMemberCostume(side, i));
        }
        for (i = 0; i < BattleSide_GetMemberCount(side) && i < 5; i++) {
            code = BattleSide_GetMemberCostume(side, i);
            /* (the base it can go back to and the forms of its forms too; in the member's costume, which they keep) */
            n = code >= 8 ? Port_SkinReachable((code - 8) / 4, forms, 8) : 0;
            for (k = 0; k < n; k++) {
                clashPartnerLoad(side, 8 + forms[k] * 4 + (code & 3));
                vanishLoad(8 + forms[k] * 4 + (code & 3));
            }
        }
    }
}

/* What Port_SkinVanish says for the teleport of the action the fighter is in; 0 = the game's. */
static s32 vanishKind(FxChr *chr) {
    extern int Port_SkinVanish(int code);
    extern s32 BtlAct_HasQueued(FxChr *chr);
    s32 act = BtlAct_GetCurrent(chr);
    s32 kind;

    if (BtlMember_GetActive(chr) == NULL) {
        return 0;
    }
    kind = Port_SkinVanish(BtlMember_GetActive(chr)[1]);
    if (kind == 0 || (act >= 0xEC && act <= 0xFA) || act == 0xFC || ((act == 0xFF || act == 0x100) && !(kind & 37))) {
        return 0; /* (transformations and member switches, the exchanges of a clash, a teleport skill, which has its own, unless the fighter leaves an after-image, has its own sound or a flash) */
    }
    /* guard button: a step aside, behind the opponent, the vanished dash. The same step leads into some attacks: those
       have the attack queued already. */
    if ((kind & 8) && (act == 0x35 || (act >= 0x20 && act <= 0x24 && !BtlAct_HasQueued(chr)))) {
        return 0;
    }
    return kind & ~8;
}

/* The costume code whose sound it is, -1 = the game's. */
s32 BtlVanish_OwnSound(FxChr *chr) {
    return (vanishKind(chr) & 4) ? BtlMember_GetActive(chr)[1] : -1;
}

/* Whether its teleport line is left out: its own sound is a voice too. */
s32 BtlVanish_IsMute(FxChr *chr) {
    return (vanishKind(chr) & 20) == 20;
}

static void vanishEnd(s32 n) {
    extern s32 BtlObj_Destroy(s32 id);

    if (sVanish[n].state == 2 && (void *)BtlObj_Get(sVanish[n].id) == sVanish[n].obj) {
        BtlObj_Destroy(sVanish[n].id);
    }
    if (sVanish[n].state == 2) {
        gObjGhost[sVanish[n].id] = 0;
    }
    sVanish[n].state = 0;
}

/* The fighter starts a teleport; 1 = the game's lines are not wanted. */
s32 BtlVanish_Leave(FxChr *chr) {
    extern s32 TagBattle_Active(void);
    extern void EftGndDust_SpawnSmoke(s32 objId, s32 amount, s32 size, s32 time);
    extern int Port_SkinVanishValue(int code, int which);
    extern int Port_SkinVanishFile(int code);
    extern int Port_SkinVanishFlash(int code);
    extern void EftVanish_StartGlow(s32 n, s32 rgb, f32 tall, Vec4 *at, s32 objId, s32 arrives);
    extern f32 BtlCharApi_GetHeight(s32 objId);
    extern void BtlCharSnd_OwnVanish(FxChr *chr, s32 code);
    extern void BtlObjPose_Keep(s32 n, FxObj *obj);
    extern s32 BtlVanish_Arrive(FxChr *chr);
    s32 kind = vanishKind(chr);
    s32 n = chr->player;
    s32 file, i;

    if (kind & 4) { /* (whatever left it out of this frame's requests) */
        BtlCharSnd_OwnVanish(chr, BtlMember_GetActive(chr)[1]);
    }

    if ((kind & 1) && n >= 0 && n < 2 && !TagBattle_Active()) {
        file = Port_SkinVanishFile(BtlMember_GetActive(chr)[1]);
        for (i = 0; file >= 0 && i < VANISH_KEPT; i++) {
            if (sVanishFile[i] == file && sVanishRes[i] >= 0) {
                vanishEnd(n);
                sVanish[n].state = 1;
                sVanish[n].res = sVanishRes[i];
                sVanish[n].ticks = Port_SkinVanishValue(BtlMember_GetActive(chr)[1], 3);
                sVanish[n].frames = 0;
                Vec4_Copy(&sVanish[n].pos, &BtlChar_GetObj(chr)->pos);
                Vec4_Copy(&sVanish[n].rot, &BtlChar_GetObj(chr)->rot);
                BtlObjPose_Keep(n, BtlChar_GetObj(chr));
                break;
            }
        }
    }
    if ((kind & 64) && n >= 0 && n < VANISH_ACTORS) {
        sLog[n].frames = 1;
        sLog[n].ground = BtlChar_GetPos(chr)->unkB0.y;
        Vec4_Copy(&sLog[n].feet, &BtlChar_GetObj(chr)->pos);
    }
    if (kind & 2) {
        i = BtlMember_GetActive(chr)[1];
        EftGndDust_SpawnSmoke(chr->objId, Port_SkinVanishValue(i, 0), Port_SkinVanishValue(i, 1),
                              Port_SkinVanishValue(i, 2));
        return 1;
    }
    if ((kind & 32) && n >= 0 && n < VANISH_ACTORS) {
        if (sFlash[n].frames > 0 && sFlash[n].hidden) { /* again before the last one was seen to arrive: that one ends here, with its trail */
            Vec4 now;
            f32 dx, dy, dz;

            BtlCharApi_GetNodePos(chr->objId, 3, &now);
            dx = now.x - sFlash[n].from.x;
            dy = now.y - sFlash[n].from.y;
            dz = now.z - sFlash[n].from.z;
            if (dx * dx + dy * dy + dz * dz > 16.0f) {
                BtlVanish_Arrive(chr);
            }
        }
        sFlash[n].rgb = Port_SkinVanishFlash(BtlMember_GetActive(chr)[1]);
        sFlash[n].frames = FLASH_WAIT;
        sFlash[n].hidden = 0;
        BtlCharApi_GetNodePos(chr->objId, 3, &sFlash[n].from);
        EftVanish_StartGlow(n, sFlash[n].rgb, BtlCharApi_GetHeight(chr->objId), &sFlash[n].from, -1, 0);
        return 1;
    }
    return 0;
}

/* It appears again after a teleport with a flash: the trail from where it left. 1 = the game's lines are not wanted. */
s32 BtlVanish_Arrive(FxChr *chr) {
    extern void EftVanish_StartGlow(s32 n, s32 rgb, f32 tall, Vec4 *at, s32 objId, s32 arrives);
    extern void EftVanish_StartTrail(s32 n, s32 rgb, f32 tall, Vec4 *from, Vec4 *to);
    extern f32 BtlCharApi_GetHeight(s32 objId);
    s32 n = chr->player;
    Vec4 to;

    if (n < 0 || n >= VANISH_ACTORS || sFlash[n].frames <= 0) {
        return 0;
    }
    sFlash[n].frames = 0;
    BtlCharApi_GetNodePos(chr->objId, 3, &to);
    EftVanish_StartTrail(n, sFlash[n].rgb, BtlCharApi_GetHeight(chr->objId), &sFlash[n].from, &to);
    EftVanish_StartGlow(n, sFlash[n].rgb, BtlCharApi_GetHeight(chr->objId), &to, chr->objId, 1);
    return 1;
}

/* The teleports that do not say that they arrive: seen again after not being seen. */
static void flashUpdate(FxChr *chr) {
    s32 n = chr->player;

    if (n < 0 || n >= VANISH_ACTORS || sFlash[n].frames <= 0) {
        return;
    }
    sFlash[n].frames--;
    if (!(BtlChar_GetObj(chr)->flags & 2)) {
        sFlash[n].hidden = 1;
    } else if (sFlash[n].hidden && ++sFlash[n].hidden > 3) { /* (request 0xD comes first, if it does) */
        BtlVanish_Arrive(chr);
    }
}

/* Whether it is still seen where it started the teleport. */
static s32 vanishStays(FxChr *chr, Vec4 *at) {
    FxObj *own = BtlChar_GetObj(chr);
    f32 dx = own->pos.x - at->x, dy = own->pos.y - at->y, dz = own->pos.z - at->z;

    return (own->flags & 2) && dx * dx + dy * dy + dz * dz < 64.0f;
}

static void logUpdate(FxChr *chr) {
    extern void EftVanish_StartLog(s32 n, f32 tall, Vec4 *feet, f32 ground);
    extern f32 BtlCharApi_GetHeight(s32 objId);
    s32 n = chr->player;

    if (n < 0 || n >= VANISH_ACTORS || sLog[n].frames <= 0) {
        return;
    }
    if (vanishStays(chr, &sLog[n].feet) && ++sLog[n].frames <= VANISH_WAIT) {
        return;
    }
    sLog[n].frames = 0;
    EftVanish_StartLog(n, BtlCharApi_GetHeight(chr->objId), &sLog[n].feet, sLog[n].ground);
}

static void vanishUpdate(FxChr *chr) {
    extern s32 BtlObj_Create(s32 type, void *res, s32 active);
    extern void *BtlRes_GetSlot(s32 number);
    extern void BtlObjAnim_PlayModel(FxObj *obj, s32 anim, s32 arg);
    extern void BtlObjPose_Keep(s32 n, FxObj *obj), BtlObjPose_Give(s32 n, FxObj *obj);
    s32 n = chr->player;
    FxObj *obj;

    if (n < 0 || n > 1 || sVanish[n].state == 0) {
        return;
    }
    if (sVanish[n].state == 1) {
        if (vanishStays(chr, &sVanish[n].pos)) {
            if (++sVanish[n].frames >= IMAGE_WAIT) {
                sVanish[n].state = 0;
            } else { /* (the last pose it is seen in) */
                Vec4_Copy(&sVanish[n].pos, &BtlChar_GetObj(chr)->pos);
                Vec4_Copy(&sVanish[n].rot, &BtlChar_GetObj(chr)->rot);
                BtlObjPose_Keep(n, BtlChar_GetObj(chr));
            }
            return;
        }
        sVanish[n].state = 0;
        sVanish[n].id = BtlObj_Create(2, BtlRes_GetSlot(sVanish[n].res), 1);
        if (sVanish[n].id < 0) {
            return;
        }
        sVanish[n].state = 2;
        sVanish[n].frames = 0;
        obj = BtlObj_Get(sVanish[n].id);
        sVanish[n].obj = obj;
        BtlObjAnim_PlayModel(obj, 0, 0);
        if (obj->anim.head == NULL || *(u8 *)obj->anim.head != 0x61) { /* (the model has no motion 0) */
            vanishEnd(n);
            return;
        }
        obj->flags &= ~0x74; /* (no outline, no shadow) */
        obj->anim.unk130 = 1;
        BtlFxObj_Place(obj, &sVanish[n].pos, &sVanish[n].rot);
        BtlObjAnim_SamplePose(obj);
        BtlObjPose_CalcMatrices(obj);
        BtlObjPose_Give(n, obj);
        BtlObj_SaveNodePositions(obj, 0);
        obj->flags &= ~0x2000000;
    } else {
        obj = BtlObj_Get(sVanish[n].id);
        if (obj == NULL || (void *)obj != sVanish[n].obj) {
            gObjGhost[sVanish[n].id] = 0;
            sVanish[n].state = 0;
            return;
        }
        if (++sVanish[n].frames >= sVanish[n].ticks) {
            vanishEnd(n);
            return;
        }
    }
    gObjGhost[sVanish[n].id] = IMAGE_FIX * (sVanish[n].ticks - sVanish[n].frames) / sVanish[n].ticks;
}

static s32 clashPartnerOn(FxChr *chr) {
    return chr->player >= 0 && chr->player < 2 && chr->partner.active &&
           clashPartnerKept(chr->player, chr->partner.res);
}

static void clashPartnerPlay(FxChr *chr, s32 res, s32 anim);

/* Brings the partner in if it is not there yet, and starts one of its motions. */
void BtlClashPartner_Play(FxChr *chr, s32 anim) {
    if (chr->player >= 0 && chr->player < 2) {
        /* (the fighter now on the stage's: member switch, transformation) */
        clashPartnerPlay(chr, clashPartnerRes(chr->player, BtlMember_GetActive(chr)[1] /* costume code */), anim);
    }
}

static void clashPartnerPlay(FxChr *chr, s32 res, s32 anim) {
    extern s32 BtlObj_Create(s32 type, void *res, s32 active);
    extern void *BtlRes_GetSlot(s32 number);
    s32 n = chr->player;
    s32 id;

    sThrowMotion[n] = -1;
    if (!chr->partner.active) {
        if (res < 0) {
            return;
        }
        id = BtlObj_Create(2, BtlRes_GetSlot(res), 1);
        if (id < 0) {
            return;
        }
        BtlPartner_Attach(chr, res, id);
    }
    if (clashPartnerOn(chr)) {
        extern void BtlObjAnim_MixModel(FxObj *obj, s32 anim, f32 weight);

        BtlPartner_PlayAnim(chr, 0x19E + anim);
        BtlObjAnim_MixModel(BtlObj_Get(chr->partner.objId), -1, 0.0f); /* (level: BtlChargePartner_Aim) */
    }
}

void BtlClashPartner_Step(FxChr *chr, s32 loop) {
    if (clashPartnerOn(chr) && BtlPartner_StepAnim(chr) && loop) {
        FxObjAnim *anim = &BtlObj_Get(chr->partner.objId)->anim;

        anim->frame = 0.0f;
        anim->prevFrame = 0.0f;
    }
}

/* Per cent of the clash camera's distance: further back when a partner stands in front of a fighter. */
s32 BtlClashPartner_CameraPercent(s32 side, s32 costume) {
    extern int Port_SkinClashCamera(int code);

    if (side < 0 || side > 1 || clashPartnerRes(side, costume) < 0) {
        return 100;
    }
    return Port_SkinClashCamera(costume);
}

static s32 sRushClass[2] = {0, 0}; /* the rush technique (class 2..4) whose charge partner copies the fighter, 0 = none */
static s32 sRushMotion[2] = {-1, -1};

static s32 sFireSize[2] = {1000, 1000}; /* the camera's size of the fighter while its charge partner fires, in thousandths */

void BtlClashPartner_End(FxChr *chr) {
    if (chr->player >= 0 && chr->player < 2) {
        sRushClass[chr->player] = 0;
        sFireSize[chr->player] = 1000;
    }
    if (clashPartnerOn(chr)) {
        sThrowMotion[chr->player] = -1;
        BtlPartner_Release(chr);
    }
}

/* Brings the partner in for a throw that has connected; a model without those motions stays away. */
void BtlClashPartner_Throw(FxChr *chr, s32 motion) {
    u8 *head;

    BtlClashPartner_Play(chr, motion);
    if (clashPartnerOn(chr)) {
        /* (an empty part of the model file may point at the next one: a motion starts with 0x61) */
        head = (u8 *)BtlObj_Get(chr->partner.objId)->anim.head;
        if (head == NULL || *head != 0x61) {
            BtlClashPartner_End(chr);
            return;
        }
        sThrowMotion[chr->player] = motion;
    }
}

/* A beam technique (charge_partner1..3= in the mod.txt; class 2, 3, 4 = technique 1, 2, the ultimate): its partner
   stands with the fighter from the start of the charge (its motion 0, looped) and fires with it (its motion 1, once).
   BtlClashPartner_Step and _End serve it too. */
void BtlChargePartner_Play(FxChr *chr, s32 cls, s32 motion) {
    extern s32 BtlSuper_GetType(FxChr *chr, s32 slot);
    extern int Port_SkinChargePartnerFile(int code, int n);
    s32 res;
    u8 *head;

    if (chr->player < 0 || chr->player > 1) {
        return;
    }
    res = clashPartnerFileRes(chr->player, Port_SkinChargePartnerFile(BtlMember_GetActive(chr)[1], cls - 2));
    if (res < 0 || (chr->partner.active && chr->partner.res != res)) {
        return;
    }
    clashPartnerPlay(chr, res, motion);
    if (clashPartnerOn(chr)) {
        head = (u8 *)BtlObj_Get(chr->partner.objId)->anim.head;
        if (head == NULL || *head != 0x61) { /* (the model has no such motion) */
            BtlClashPartner_End(chr);
        }
    }
    /* a chargeable technique (type 2) is seen from the same distance while it is held as when it is fired */
    if ((motion == 1 || (motion == 0 && BtlSuper_GetType(chr, cls) == 2)) && clashPartnerOn(chr)) {
        extern int Port_SkinChargeFireSize(int code, int n);

        sFireSize[chr->player] = Port_SkinChargeFireSize(BtlMember_GetActive(chr)[1], cls - 2);
    } else {
        sFireSize[chr->player] = 1000;
    }
}

/* The partner of a beam or chargeable technique aims with the fighter, right after its BtlAct_SetPitchMotion: motions 2 / 3
   of its model = the charge (0) aimed up / down, 4 / 5 = the shot (1) aimed up / down. Without them it stays level, and so
   does the model that also trades blows and throws (clash_partner=): those numbers are other motions there. */
void BtlChargePartner_Aim(FxChr *chr, s32 cls) {
    extern int Port_SkinChargePartnerFile(int code, int n), Port_SkinClashPartnerFile(int code);
    extern void BtlObjAnim_MixModel(FxObj *obj, s32 anim, f32 weight);
    extern s32 BtlObjAnim_GetModelMotion(FxObj *obj);
    extern f32 BtlAct_GetPitchWeight(FxChr *chr);
    FxObj *obj;
    f32 t;
    s32 code;
    s32 motion;

    if (!clashPartnerOn(chr) || sRushClass[chr->player] != 0) {
        return;
    }
    code = BtlMember_GetActive(chr)[1];
    if (Port_SkinChargePartnerFile(code, cls - 2) == Port_SkinClashPartnerFile(code)) {
        return;
    }
    obj = BtlObj_Get(chr->partner.objId);
    motion = BtlObjAnim_GetModelMotion(obj);
    if (motion != 0 && motion != 1) {
        return;
    }
    t = BtlAct_GetPitchWeight(chr);
    BtlObjAnim_MixModel(obj, motion * 2 + (t < 0.0f ? 3 : 2), t < 0.0f ? -t : t);
}

/* A rush technique with a charge partner: it copies the fighter frame by frame. Its motions: 0, 1 = the charge, 2, 3 = the
   dash, 4 = the start of the hit sequence (it goes away when this one ends), 5 = the end of a dash that missed. */
void BtlRushPartner_Begin(FxChr *chr, s32 cls) {
    if (chr->player < 0 || chr->player > 1) {
        return;
    }
    BtlChargePartner_Play(chr, cls, 0);
    if (clashPartnerOn(chr)) {
        sRushClass[chr->player] = cls;
        sRushMotion[chr->player] = 0;
    }
}

static void rushPartnerFollow(FxChr *chr) {
    s32 n = chr->player;
    s32 cls = sRushClass[n];
    s32 motion;
    FxObjAnim *own;
    FxObjAnim *anim;

    switch (BtlAnim_GetId(chr) - (cls * 0x22 + 0xC1)) {
    case 0: motion = 0; break;
    case 1: motion = 1; break;
    case 2: motion = 2; break;
    case 3: motion = 3; break;
    case 6: motion = 5; break;
    case 0x17: motion = 4; break;
    default: motion = -1; break;
    }
    if (motion < 0) {
        BtlClashPartner_End(chr);
        return;
    }
    if (motion != sRushMotion[n]) {
        BtlChargePartner_Play(chr, cls, motion);
        sFireSize[n] = 1000;
        if (!clashPartnerOn(chr)) { /* (the model has no such motion) */
            return;
        }
        sRushMotion[n] = motion;
    }
    own = &BtlChar_GetObj(chr)->anim;
    anim = &BtlObj_Get(chr->partner.objId)->anim;
    if (motion == 4 && own->frame >= anim->end) {
        BtlClashPartner_End(chr);
        return;
    }
    anim->frame = own->frame < anim->end ? own->frame : anim->end;
    anim->prevFrame = own->prevFrame < anim->end ? own->prevFrame : anim->end;
}

/* Whether a partner of the mod.txt's is with the fighter now. */
s32 BtlChargePartner_IsWith(FxChr *chr) {
    return clashPartnerOn(chr);
}

/* How many times its height the camera should take the fighter for: a giant beside it does as a giant of the game's. */
f32 BtlChargePartner_CameraSize(FxChr *chr) {
    return clashPartnerOn(chr) ? sFireSize[chr->player] / 1000.0f : 1.0f;
}

/* Whether the partner now with the fighter is its double: a charge partner in the fighter's own costume. */
static s32 chargePartnerIsDouble(FxChr *chr) {
    extern int Port_SkinChargePartnerFile(int code, int n), Port_SkinChargePartnerSame(int code, int n);
    s32 code;
    s32 n;

    if (!clashPartnerOn(chr)) {
        return 0;
    }
    code = BtlMember_GetActive(chr)[1];
    for (n = 0; n < 3; n++) {
        if (Port_SkinChargePartnerSame(code, n) &&
            clashPartnerFileRes(chr->player, Port_SkinChargePartnerFile(code, n)) == chr->partner.res) {
            return 1;
        }
    }
    return 0;
}

/* The hit sequence of a technique begins: a charge partner that does not take part in it must be gone. */
void BtlChargePartner_EndForSequence(FxChr *chr) {
    if (chr->player >= 0 && chr->player < 2 && sRushClass[chr->player] == 0) {
        BtlClashPartner_End(chr);
    }
}

/* A shot that falls on the opponent (fall_from1..3= in the mod.txt): while it is still far away it asks, frame by frame,
   for the opponent to be held; the technique's action (BtlAct_SuperBeamHandler) does it. */
static s32 sFallHold[2] = {0, 0};

s32 BtlFallShot_Get(s32 objId, s32 slot, f32 *from, f32 *release) {
    extern FxChr *BtlChar_FindByObjId(s32 objId);
    extern int Port_SkinFallFrom(int code, int n, float *from, float *release);
    FxChr *chr = BtlChar_FindByObjId(objId);

    return chr != NULL && Port_SkinFallFrom(BtlMember_GetActive(chr)[1], slot - 2, from, release);
}

s32 BtlNegative_IsOn(void) {
    return sNegative[0] > 0 || sNegative[1] > 0;
}

/* Once per frame and fighter: counts down and starts again at each event 0x20000 of a hit sequence. */
void BtlNegative_Update(FxChr *chr) {
    extern int Port_SkinNegative(int code, int n, int step);
    s32 n;

    if (chr->side < 0 || chr->side >= 2) {
        return;
    }
    if (sNegative[chr->side] > 0) {
        sNegative[chr->side]--;
    }
    if (!BtlObjAnim_TestEvent(BtlChar_GetObj(chr), 0x20000)) {
        return;
    }
    for (n = 0; n < 3; n++) {
        s32 step = BtlAnim_GetId(chr) - ((n + 2) * 0x22 + 0xC1 + 0x17);

        if (step >= 0 && step < 5) {
            s32 frames = Port_SkinNegative(BtlMember_GetActive(chr)[1], n, step);

            if (frames > 0) {
                sNegative[chr->side] = frames;
            }
        }
    }
}

/* shot_clones1..3= of the fighter's mod.txt: how many clones technique `slot` throws (0 without it). */
s32 BtlShotClones_Get(s32 objId, s32 slot, f32 *space, f32 *height) {
    extern FxChr *BtlChar_FindByObjId(s32 objId);
    extern int Port_SkinShotClones(int code, int n, float *space, float *height);
    FxChr *chr = BtlChar_FindByObjId(objId);

    return chr != NULL ? Port_SkinShotClones(BtlMember_GetActive(chr)[1], slot - 2, space, height) : 0;
}

/* fall_break1..3= of the fighter's mod.txt, 0 without it. */
f32 BtlFallShot_BreakRadius(s32 objId, s32 slot) {
    extern FxChr *BtlChar_FindByObjId(s32 objId);
    extern int Port_SkinFallBreak(int code, int n);
    FxChr *chr = BtlChar_FindByObjId(objId);

    return chr != NULL ? Port_SkinFallBreak(BtlMember_GetActive(chr)[1], slot - 2) / 1000.0f : 0.0f;
}

/* mi-version: fall_break1..3= in the hit sequence of a throw (attacker, actions 0x12D..0x12F), once each: the second step
   breaks the stage around the attacker (the second value) and the event 0x4000 around the opponent. A falling shot has
   its own explosion (rushShotFallBreak, eft_k.c). */
static u8 sThrowBroke[2]; /* 1 the start, 2 the explosion, 4 asked for this frame */

static void throwBreakAround(FxChr *chr, s32 objId, s32 milli, const char *what) {
    extern s32 BtlStage_BreakAround(s32 objId, Vec4 *pos, f32 radius);
    Vec4 pos;
    s32 count;

    BtlCharApi_GetNodePos(objId, 3, &pos);
    count = BtlStage_BreakAround(chr->objId, &pos, milli / 1000.0f);
    fprintf(stderr, "bt4: throw %s breaks: %d objects within %d of %d %d %d\n", what, count, milli / 1000, (s32)pos.x,
            (s32)pos.y, (s32)pos.z);
}

void BtlThrow_BreakStage(FxChr *chr) {
    extern int Port_SkinFallBreak(int code, int n), Port_SkinFallBreakStart(int code, int n);
    extern s32 BtlCharApi_GetOpponentObjId(s32 objId);
    s32 n;
    s32 code;
    s32 milli;
    s32 step;
    f32 from;
    f32 release;

    if (chr->player < 0 || chr->player > 1) {
        return;
    }
    n = BtlAct_GetCurrent(chr) - 0x12D;
    if (n < 0 || n > 2) {
        sThrowBroke[chr->player] = 0;
        return;
    }
    code = BtlMember_GetActive(chr)[1];
    step = BtlAnim_GetId(chr) - ((n + 2) * 0x22 + 0xC1 + 0x17);
    if (step == 0 && (sThrowBroke[chr->player] & 1)) { /* (another sequence right after the last) */
        sThrowBroke[chr->player] = 0;
    }
    if (step >= 1 && step <= 4 && !(sThrowBroke[chr->player] & 1)) {
        sThrowBroke[chr->player] |= 1;
        milli = Port_SkinFallBreakStart(code, n);
        if (milli > 0) {
            throwBreakAround(chr, chr->objId, milli, "start");
        }
    }
    if (step >= 0 && step <= 4 && !(sThrowBroke[chr->player] & 6) && BtlAnim_TestAttr(chr, 0x4000)) {
        sThrowBroke[chr->player] |= 4; /* (a frame later: on a cut the opponent may not have been moved to its place yet) */
    } else if (sThrowBroke[chr->player] & 4) {
        sThrowBroke[chr->player] ^= 4 | 2;
        milli = Port_SkinFallBreak(code, n);
        if (milli > 0 && !BtlFallShot_Get(chr->objId, n + 2, &from, &release)) {
            throwBreakAround(chr, BtlCharApi_GetOpponentObjId(chr->objId), milli, "explosion");
        }
    }
}

/* scene_fit1..3= in the mod.txt: the hit sequence of a throw made for an opponent of one height, fitted to the one it has.
   Returns the technique (0..2), or -1 outside of it; fit = the height, the opponent's distance in front of the fighter,
   the first and last frame of the shot that shows them holding the partner's model, the frame that model is back at,
   how high that opponent's hips are (0: not given). */
static s32 throwSceneFit(FxChr *chr, f32 *fit, f32 *height) {
    extern int Port_SkinSceneFit(int code, int n, float *fit);
    extern s32 BtlCharApi_GetOpponentObjId(s32 objId);
    extern f32 BtlCharApi_GetHeight(s32 objId);
    s32 n = BtlAct_GetCurrent(chr) - 0x12D;

    if (n < 0 || n > 2 || !Port_SkinSceneFit(BtlMember_GetActive(chr)[1], n, fit)) {
        return -1;
    }
    *height = BtlCharApi_GetHeight(BtlCharApi_GetOpponentObjId(chr->objId));
    return *height > 1.0f ? n : -1;
}

/* The opponent hangs by the hips from the fighter's node 52: a giant would stand waist-deep in the ground, a child in the
   air. holdPos goes up or down so that the feet are where those of the opponent it was made for are. */
void BtlThrow_FitHold(s32 holderId, f32 heldRootY, f32 heldNodeY, f32 *holdY) {
    extern FxChr *BtlChar_FindByObjId(s32 objId);
    FxChr *chr = BtlChar_FindByObjId(holderId);
    f32 fit[6];
    f32 height;

    if (chr != NULL && throwSceneFit(chr, fit, &height) >= 0 && fit[5] > 0.0f) {
        *holdY -= (heldRootY - heldNodeY) - fit[5];
    }
}

/* How far up the partner's model goes, so that its bottom rests on the opponent's hands (they do not grow quite as the
   height does). Not in the shots between, which are the fighter's own. */
static f32 throwPartnerLift(FxChr *chr) {
    extern f32 BtlCharApi_GetChargedUnkC78(s32 objId);
    f32 fit[6];
    f32 height;
    f32 time;

    if (throwSceneFit(chr, fit, &height) < 0) {
        return 0.0f;
    }
    time = BtlCharApi_GetChargedUnkC78(chr->objId);
    if (time >= fit[3] + 1.0f && time < fit[4]) {
        return 0.0f;
    }
    return (height - fit[0]) * (height > fit[0] ? 1.15f : 1.6f);
}

/* The scene's camera (its position, relative to the fighter): in that one shot, as far from the opponent's feet as they
   are tall. */
void BtlThrow_FitCamera(s32 objId, f32 time, f32 *pos) {
    extern FxChr *BtlChar_FindByObjId(s32 objId);
    FxChr *chr = BtlChar_FindByObjId(objId);
    f32 fit[6];
    f32 height;

    if (chr == NULL || throwSceneFit(chr, fit, &height) < 0 || time < fit[2] || time >= fit[3] + 1.0f) {
        return;
    }
    height /= fit[0];
    pos[0] *= height;
    if (height > 1.0f) { /* (from lower down, to see more than the head and arms of a giant) */
        pos[1] = pos[1] * height + fit[5] * (height < 2.0f ? height - 1.0f : 1.0f);
    } else { /* (the hips are 3 above the scene's origin) */
        pos[1] = (pos[1] - fit[5] + 3.0f) * height + fit[5] - 3.0f;
    }
    pos[2] = (pos[2] + fit[1]) * height - fit[1];
}

void BtlFallShot_Hold(s32 objId) {
    extern FxChr *BtlChar_FindByObjId(s32 objId);
    FxChr *chr = BtlChar_FindByObjId(objId);

    if (chr != NULL && chr->player >= 0 && chr->player < 2) {
        sFallHold[chr->player] = 2; /* (the action may run before or after the effect) */
    }
}

s32 BtlFallShot_TakeHold(FxChr *chr) {
    if (chr->player < 0 || chr->player > 1 || sFallHold[chr->player] <= 0) {
        return 0;
    }
    sFallHold[chr->player]--;
    return 1;
}

/* During a throw: the partner's motion and frame are the fighter's. */
static void clashPartnerFollow(FxChr *chr) {
    FxObjAnim *own;
    FxObjAnim *anim;
    s32 motion;

    if (clashPartnerOn(chr) && sRushClass[chr->player] != 0) {
        rushPartnerFollow(chr);
        return;
    }
    if (!clashPartnerOn(chr) || sThrowMotion[chr->player] < 0) {
        return;
    }
    switch (BtlAnim_GetId(chr)) {
    case 0x96:
        motion = 3;
        break;
    case 0x98:
        motion = 4;
        break;
    default:
        return;
    }
    if (motion != sThrowMotion[chr->player]) {
        BtlClashPartner_Throw(chr, motion);
        if (!clashPartnerOn(chr)) {
            return;
        }
    }
    own = &BtlChar_GetObj(chr)->anim;
    anim = &BtlObj_Get(chr->partner.objId)->anim;
    anim->frame = own->frame < anim->end ? own->frame : anim->end;
    anim->prevFrame = own->prevFrame < anim->end ? own->prevFrame : anim->end;
}
#endif

/* Destroys the partner object and frees its resource slot. */
void BtlPartner_Release(FxChr *chr) {
    FxPartner *p = &chr->partner;

    if (p->active) {
        BtlObj_Destroy(p->objId);
#ifdef PORT
        if (!BtlClashPartner_IsKept(p->res))
#endif
        BtlRes_Free(p->res);
        p->res = 0;
        p->objId = 0;
        p->active = 0;
    }
}

/* Manager pass (stage 6): puts the partner on the fighter and runs its animation and pose passes. */
void BtlPartner_Update(FxChr *chr) {
    FxPartner *p = &chr->partner;
    FxObj *obj;
    FxObj *partner;
    Vec4 *pos;

#ifdef PORT
    vanishUpdate(chr);
    logUpdate(chr);
    flashUpdate(chr);
    clashPartnerFollow(chr);
#endif
    if (p->active) {
        obj = BtlChar_GetObj(chr);
        pos = &obj->pos;
        partner = BtlObj_Get(p->objId);
#ifdef PORT
        {
            Vec4 lifted;

            Vec4_Copy(&lifted, pos);
            if (!clashPartnerOn(chr)) {
                lifted.y -= throwPartnerLift(chr);
            }
            BtlFxObj_Place(partner, &lifted, &obj->rot);
        }
#else
        BtlFxObj_Place(partner, pos, &obj->rot);
#endif
        BtlObj_SaveNodePositions(partner, 0);
        BtlObjAnim_SamplePose(partner);
        BtlObjAnim_UpdateEvents(partner);
        BtlFxObj_HandleSubStateEvents(partner);
        BtlObjPose_CalcMatrices(partner);
        BtlObj_UpdateChains(partner);
        BtlObjPose_CalcMatrices(partner);
        partner->flags &= ~0x2000000;
#ifdef PORT
        if (chargePartnerIsDouble(chr)) {
            extern void BtlObj_CopyLook(FxObj *obj, FxObj *src);

            BtlObj_CopyLook(partner, obj);
        }
#endif
    }
}

/* Manager pass (stage 10): the partner's animation events. */
void BtlPartner_UpdateEvents(FxChr *chr) {
    FxPartner *p = &chr->partner;

    if (p->active) {
        BtlPartner_HandleEvents(BtlObj_Get(p->objId), chr);
    }
}

/* Starts the partner animation that belongs to a fighter animation number (those from 0x19E up). */
#ifdef PORT
extern void BtlObjAnim_PlayTechniqueModel(FxObj *obj, s32 anim, s32 move);
#endif
void BtlPartner_PlayTechniqueAnim(FxChr *chr, s32 anim, s32 move) {
    FxPartner *p = &chr->partner;
    FxObj *obj;

    if (!p->active) {
        return;
    }
    if (anim < 0x19E) {
        return;
    }
    obj = BtlObj_Get(p->objId);
#ifdef PORT
    BtlObjAnim_PlayTechniqueModel(obj, anim - 0x19E, move);
#else
    (void)move;
    BtlObjAnim_PlayModel(obj, anim - 0x19E, 0);
#endif
#ifdef PORT
    if(getenv("BT4_VFX_TRACE"))printf("bt4-vfx partner obj=%d anim=%d head=%p flags=%x\n",p->objId,anim-0x19E,obj->anim.head,obj->flags);
#endif
    if (obj->anim.head == NULL) {
        obj->flags &= ~2;
    } else if (obj->anim.head->unk2 == 0) {
        obj->flags &= ~2;
    }
    obj->flags &= ~0x20;
    obj->flags &= ~0x40;
    switch (BtlObj_GetMouthMode(obj)) {
    case 9:
    case 10:
    case 11:
    case 12:
        BtlObj_SetSubState(obj, 0, 0);
        break;
    }
    obj->anim.unk130 = 1;
}

void BtlPartner_PlayAnim(FxChr *chr, s32 anim) {
    BtlPartner_PlayTechniqueAnim(chr, anim, -1);
}

#ifdef PORT
s32 BtlPartner_TechniqueModelVisible(FxChr *chr) {
    FxPartner *p = &chr->partner;
    if (!p->active) return 0;
    FxObj *obj = BtlObj_Get(p->objId);
    return (obj->flags & 2) && obj->anim.head != NULL && obj->anim.head->unk2 != 0;
}
#endif

/* Advances the partner animation by its step; 1 when it has reached its end (or there is no partner). */
s32 BtlPartner_StepAnim(FxChr *chr) {
    FxPartner *p = &chr->partner;
    s32 done = 0;
    FxObjAnim *anim;

    if (!p->active) {
        return 1;
    }
    anim = &BtlObj_Get(p->objId)->anim;
    anim->prevFrame = anim->frame;
    anim->frame += anim->step;
    if (anim->frame >= anim->end) {
        anim->frame = anim->end;
        done = 1;
    }
    return done;
}

/* Sets or clears partner object flag 0x10. */
void BtlPartner_SetFlag10(FxChr *chr, s32 on) {
    FxPartner *p = &chr->partner;
    FxObj *obj;

    if (p->active) {
        obj = BtlObj_Get(p->objId);
        if (on) {
            obj->flags |= 0x10;
        } else {
            obj->flags &= ~0x10;
        }
    }
}

/* Links the partner object to the fighter's object (BtlObj_CopyLipTables). */
void BtlPartner_LinkToOwner(FxChr *chr) {
    FxPartner *p = &chr->partner;

    if (p->active) {
        BtlObj_CopyLipTables(BtlObj_Get(p->objId), BtlChar_GetObj(chr));
    }
}

/* The partner object. Without one the original falls off the end (the caller gets the 0 left in the result register). */
FxObj *BtlPartner_GetObj(FxChr *chr) {
    FxPartner *p = &chr->partner;

    if (p->active) {
        return BtlObj_Get(p->objId);
    }
}

/* Gives the partner a horizontal velocity along a yaw. */
void BtlPartner_PushAngle(FxChr *chr, f32 yaw, f32 speed, f32 arg) {
    FxPartner *p = &chr->partner;
    Vec4 v;
    FxObj *obj;

    if (p->active) {
        obj = BtlObj_Get(p->objId);
        v.x = Mathf_Sin(yaw) * speed;
        v.y = 0.0f;
        v.z = Mathf_Cos(yaw) * speed;
        v.w = 0.0f;
        BtlObj_AddPush(obj, &v, arg);
    }
}

/* Gives the partner a velocity of a given speed along a direction (ignored when the direction is shorter than 0.0001). */
void BtlPartner_PushDir(FxChr *chr, Vec4 *dir, f32 speed, f32 arg) {
    FxPartner *p = &chr->partner;
    Vec4 v;
    FxObj *obj;
    f32 len;

    if (p->active) {
        obj = BtlObj_Get(p->objId);
        len = Vec3_Length(dir);
        if (!(len < 0.0001f)) {
            Vec4_Scale(&v, dir, 1.0f / len);
            Vec4_Scale(&v, &v, speed);
            BtlObj_AddPush(obj, &v, arg);
        }
    }
}

/* Forwards two floats to BtlObj_AddSway on the partner. */
void BtlPartner_SetObjFloats(FxChr *chr, f32 a, f32 b) {
    FxPartner *p = &chr->partner;

    if (p->active) {
        BtlObj_AddSway(BtlObj_Get(p->objId), a, b);
    }
}

/* Partner object flag 0x80 = on, while its action has attribute 0x200000 (only with flag 2 set). */
void BtlPartner_SetFlag80(FxChr *chr, s32 on) {
    FxPartner *p = &chr->partner;
    s32 set = 0;
    FxObj *obj;

    if (p->active) {
        obj = BtlObj_Get(p->objId);
        if (obj != NULL && obj->action != NULL) {
            if (obj->action->attr & 0x200000) {
                set = on != 0;
            }
        }
        if (set) {
            if ((*(u64 *)&obj->flags & 0x82) != 0x82) {
                obj->flags |= 0x80;
            }
        } else {
            if ((*(u64 *)&obj->flags & 0x82) == 0x82) {
                obj->flags &= ~0x80;
            }
        }
    }
}
