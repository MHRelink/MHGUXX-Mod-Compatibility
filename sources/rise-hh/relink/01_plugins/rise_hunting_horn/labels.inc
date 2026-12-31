/* Page-local names shared by the box, overlay and combat hints. */
static const char *const labels[5][3][2]={
    {{"旋律模式：奏","Melody Mode: Performance"},{"旋律模式：响","Melody Mode: Echo"}},
    {{"挥舞连击","Swing Combo"},{"二连挥舞连击","Swing Combo: Double"}},
    {{"敲打","Overhead Smash"},{"击乐","Melodic Slap"}},
    {{"滑弦冲击","Slide Beat"},{"铁虫丝响打","Silkbind Shockwave"}},
    {{"震打","Earthshaker"},{"共鸣音珠","Bead of Resonance"},{"炸裂音珠","Sonic Bloom"}}
};
static const char *const descriptions[5][3][2]={
    {{"连续记录两个相同音符自动发动旋律。\n演奏起手可回避。","Two matching notes trigger a melody.\nPerform to dodge and improve yourself."},
     {"用演奏一次发动谱面中各色旋律。\n三音演奏的准备状态会保留。","Perform to play each color on the staff.\nA reserved trio remains available."}},
    {{"用挥舞继续攻击并记录音符。","Follow up with a single swing."},
     {"以两次连续挥击继续进攻。","Follow up with a two-hit swing."}},
    {{"向前举起狩猎笛，向地面敲打。","Lift the horn for a forward smash."},
     {"边前进边击打，用音波追加攻击。","Strike while moving and emit a pulse."}},
    {{"消耗一只翔虫滑行突进并演奏。","Use one Wirebug to advance and perform."},
     {"消耗一只翔虫跃起，落地后短时间内\n命中时追加音波。","Leap with one Wirebug. Land to gain\nextra shockwaves on contact."}},
    {{"消耗两只翔虫。刺中后引爆音波。","Use two Wirebugs. A successful thrust\nsends a shockwave into the target."},
     {"消耗两只翔虫放置音珠。\n演奏时音珠会共鸣。","Use two Wirebugs to place a bead\nthat echoes your performances."},
     {"消耗两只翔虫放置音珠。\n发动旋律使其膨胀并爆炸。","Use two Wirebugs to place a cocoon.\nMelodies build it up until it bursts."}}
};
