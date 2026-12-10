# Regenerates BB8_Drive/web_ui.h from web/index.html, web/manifest.json, web/icon.svg
import pathlib
W = pathlib.Path(__file__).parent / 'web'
out = ['// GENERATED from the web/ folder by make_web_ui.py - edit web/index.html, then re-run.', '#pragma once', '']
for name, var in (('index.html', 'PAGE_HTML'), ('manifest.json', 'PAGE_MANIFEST'), ('icon.svg', 'PAGE_ICON')):
    t = (W / name).read_text()
    assert ')BB8"' not in t
    out.append(f'static const char {var}[] = R"BB8({t})BB8";\n')
(pathlib.Path(__file__).parent / 'BB8_Drive' / 'web_ui.h').write_text('\n'.join(out))
print('web_ui.h written')
