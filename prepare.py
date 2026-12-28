import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
sys.path.insert(0, 'upstream/tools')
import asm, wide_gen

# Only generate the widescreen patch table. Both 68000s run the disc
# through the upstream interpreter, without embedding game programs.
segments = []
for path in sorted(Path('upstream/asm').glob('*.s')):
    name, _, data = asm.assemble(str(path.resolve()), None)
    segments.append((name, data))
wide_gen.generate(segments, 'build/wide_tab.c')

src = Path('upstream/src')
intro = (src/'intro.c').read_text()
Path('build/intro.c').write_text(intro[:intro.index('#ifdef _WIN32')] + """
extern char intro_path[1024];
static const char *find_file(void) { return *intro_path ? intro_path : NULL; }
""" + intro[intro.index('// one line for the menu'):])
entry = (src/'main.c').read_text()
Path('build/entry.c').write_text(entry[:entry.index('static void write_bmp')] +
    entry[entry.index('int game_picture'):entry.index('// script lines')] +
    entry[entry.index('bool machine_start'):entry.index('bool app_save_state')])
font = ImageFont.load_default()
with open('build/font.h','w') as out:
    print('static const unsigned short glyphs[128][16] = {',file=out)
    for c in range(128):
        im = Image.new('1',(12,16))
        if c >= 32:
            ImageDraw.Draw(im).text((0,1),chr(c),font=font,fill=1)
        print('{'+','.join(str(sum(im.getpixel((x,y))<<x for x in range(12))) for y in range(16))+'},',file=out)
    print('};',file=out)
video = (src/'video.c').read_text()
Path('build/scale.h').write_text(video[video.index('static void scale2x'):video.index('static void scale3x')])
