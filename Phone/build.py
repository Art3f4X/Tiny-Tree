"""Makes TinyTree.html (one file, works in any browser) from src/. Numbers, words, letters and sounds are read from the stick's own files."""
import re, json, runpy, os
os.chdir(os.path.dirname(os.path.abspath(__file__))); S = '../TinyTreeStick/'; rd = lambda f: open(f, encoding='utf-8').read()
t = rd(S + 'tree.h'); rows = re.search(r'static const Species SP\[6\] = \{\n(.*?)\n\};', t, re.S)[1]
KEYS = 'name good bad photo thirst growth cost heat frost pests tough hunger girth lift spread autumn spring summer fallA fallB bark leaf blossom white warm cold warmth dry'.split()
sp = []
for r in rows.split('\n'):
    v = json.loads('[' + re.sub(r'(?<![\d])(-?)\.(\d)', r'\g<1>0.\2', re.sub(r'(?<=[\d])f\b', '', r.strip().rstrip(','))[1:-1]).replace('{', '[').replace('}', ']') + ']'); assert len(v) == len(KEYS), r; sp.append(dict(zip(KEYS, v)))
font = [[int(x) for x in m.split(',')] for m in re.findall(r'^\{([\d,]+)\}', rd(S + 'font.h'), re.M)]; assert len(font) == 95
tunes = {n: [int(x) for x in v.split(',')] for n, v in re.findall(r'TUNE\((\w+), ([\d, ]+)\)', rd(S + 'hw.h'))}
words = dict(re.findall(r'^  \{"(.*?)", "(.*?)"\},$', rd(S + 'lang.h'), re.M)); lesson = [''] + re.findall(r'^  "(.*?)"[,}]', rd(S + 'lesson.h'), re.M); assert len(lesson) == 13
data = '\n'.join(f'const {k} = {json.dumps(v, separators=(",", ":"))};' for k, v in dict(SP=sp, FONT=font, T=tunes, WORDS=words, LESSON=lesson).items())
js = data + '\n' + rd('src/rules.js') + rd('src/judge.js') + rd('src/draw.js') + rd('src/game.js') + rd('src/touch.js') + rd('src/shelf.js'); open('build_core.js', 'w', encoding='utf-8').write(js)
both = rd('src/game.js') + rd('src/touch.js') + rd('src/shelf.js'); known = set(words) | set(re.findall(r'"([^"]+)": "', both))
miss = {m for m in re.findall(r'(?:L_|F)\("((?:[^"\\]|\\.)*)"', both) if m not in known}; assert not miss, miss
if os.path.exists('src/page.html'): open('TinyTree.html', 'w', encoding='utf-8', newline='\n').write(rd('src/page.html').replace('/*GAME*/', js + rd('src/phone.js'))); print('TinyTree.html', os.path.getsize('TinyTree.html') // 1024, 'kB')
print(len(words), 'words', len(tunes), 'tunes')
