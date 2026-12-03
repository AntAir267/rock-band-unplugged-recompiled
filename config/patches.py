# Rock Band Unplugged: where the port changes the game's code (AntStation psp/tools/mipsc.py). Hooks are in game/rbu.c.
# 0x08af6e9c, 0x08af6ebc: the song time the game's per-frame poll hands to the note judging and to the phrase and bar
# tracking: lag calibration
# 0x08af6cec (player object +0x658, kept at 0x08b7ba50: venue, camera, band) and 0x08af6eb8 (song seconds at +0x284: the
# highway): the times the picture follows the music by: video lag
PATCH_AFTER = {0x08af6e9c: 'rbu_judge_time(c);', 0x08af6ebc: 'rbu_judge_time(c);', 0x08af6cec: 'rbu_draw_time(c);',
               0x08af6eb8: 'rbu_draw_secs(c);'}
PATCH_ENTRY = {}
PATCH_JUMP = {}
HOOKS = ['void rbu_judge_time(CPU *c);', 'void rbu_draw_time(CPU *c);', 'void rbu_draw_secs(CPU *c);']
