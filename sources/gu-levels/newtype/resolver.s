@ GU 1.4.0 / gu-levels 0.9.28. These are disjoint slices of the already
@ managed patches. Branch operands below are absolute GU offsets and are
@ converted to PC-relative displacements by skill_levels.py.
@ fp = transient piece. r6 scans the three native decoration fields.
@ Reject non-GU items. Preserve both signed traits of GU decorations.
.org 0xddfa0
    movw r5, #2888
    ldr r0, [pc, #0x198]
    ldr r0, [pc, r0]
    ldr r0, [r0]
    cmp r1, r5
    bhi 0xddfd0
    bl 0x194230
    cmp r0, #0
    beq 0xddfd0
    mov r5, r0
    ldrb r1, [r5, #5]
    b 0xdfed4
.org 0xdfed4
    ldrsb r2, [r5, #7]
    mov r0, fp
    bl 0xddb84
    ldrb r1, [r5, #6]
    ldrsb r2, [r5, #8]
    mov r0, fp
    bl 0xddb84
    b 0xddfd0

@ r0 is the skill row. r1 is the signed total, r3 the current trait.
@ Only a projected LOCAL weapon has the empty-row tag. Other participants
@ use the original GU table, including penalties. Keep ip intact.
.org 0xdfdb0
    ldr r2, [r9, #60]
    cmp r2, #0
    ldrbne r2, [r2, #42]
    cmp r2, #124
    ldrh r2, [r3, #6]
    beq 0xddbf4
    cmp r2, #206
    bhs 0xdddb8
    cmp r1, #10
    blt 0xe0760
    cmp r1, #15
    ldrhlt r0, [r0, #16]
    bxlt lr
    cmp r1, #20
    ldrhlt r0, [r0, #18]
    bxlt lr
    cmp r1, #25
    ldrhge r0, [r0, #22]
    ldrhlt r0, [r0, #20]
    bx lr
.org 0xe0760
    cmn r1, #10
    bgt 0xdddb8
    cmn r1, #15
    ldrhgt r0, [r0, #14]
    bxgt lr
    cmn r1, #20
    b 0xdfe00
.org 0xdfe00
    ldrhle r0, [r0, #10]
    ldrhgt r0, [r0, #12]
    bx lr

@ All original GU trees have at most three distinct positive ranks.
@ Avoid ever reading a GU penalty as a level 5..7 effect. The four
@ extension-only effects use the same rank recorder as other levels.
.org 0xddbf4
    cmp r2, #206
    bhs 0x2a5f6c
    cmp r1, #3
    movgt r1, #3
    cmplt r1, #2
    blt 0x2a5f6c
    cmp r2, #69
    movweq r2, #350
    cmp r2, #86
    b 0x6325a0
.org 0x6325a0
    movweq r2, #334
    cmp r2, #188
    movweq r2, #355
    b 0xe07d0
.org 0xe07d0
    cmp r2, #90
    cmpeq r1, #3
    movweq r2, #333
    b 0xde524
.org 0xde524
    cmp r2, #206
    bhs 0xddc4c
    b 0x2a5f6c

@ Read exactly the 251 native rows in the original fitting menu, even
@ though the file also holds inert compatibility rows for older saves.
.org 0x194238
    cmp r1, #251
    movhs r0, #0
    bxhs lr
    nop
.org 0x195258
    movne r5, #251

@ Restore the signed second lines in both original decoration tooltips.
@ Shared combat code occupies the rest of the old UI routines, so use
@ the existing 21 unused instructions after the return at 0x560d6c.
@ GU tree IDs are also their localized text indices.
.org 0x580e9c
    ldrb r1, [r6, #6]
    lsls r1, r1, #1
    b 0x560d70
.org 0x560d70
    beq 0x580ee8
    ldr r0, [sp, #0x18]
    ldr r0, [r0]
    bl 0xb84114
    mov r3, r0
    ldr r0, [sp, #0x20]
    add r8, r0, r7, lsl #3
    ldr r2, [r8, #4]
    mov r0, r4
    b 0x580ee0
.org 0x62af88
    ldrb r1, [r5, #6]
    lsls r1, r1, #1
    beq 0x62affc
    ldr r0, [pc, #0xac]
    add r0, r0, #24
    ldr r0, [pc, r0]
    ldr r0, [r0]
    b 0x560d98
.org 0x560d98
    bl 0xb84114
    mov r3, r0
    mov r0, r4
    mov r1, #37
    mov r2, #9
    bl 0x56ea08
    ldrsb r3, [r5, #8]
    mov r0, #0
    mov r1, #37
    b 0x62afe0
