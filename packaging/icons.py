"""Rebuild bundled icons from the supplied SVGs with librsvg, Cairo and ImageMagick."""
import ctypes as c
from pathlib import Path
import subprocess
import os
os.chdir(Path(__file__).resolve().parents[1])
r=c.CDLL('librsvg-2.so.2')
g=c.CDLL('libcairo.so.2')
P,I,D=c.c_void_p,c.c_int,c.c_double
def bind(lib,name,result,*args):
    f=getattr(lib,name)
    f.restype=result
    f.argtypes=args
    return f
read=bind(r,'rsvg_handle_new_from_file',P,c.c_char_p,P)
render=bind(r,'rsvg_handle_render_cairo',I,P,P)
make=bind(g,'cairo_image_surface_create',P,I,I,I)
context=bind(g,'cairo_create',P,P)
scale=bind(g,'cairo_scale',None,P,D,D)
write=bind(g,'cairo_surface_write_to_png',I,P,c.c_char_p)
sizes=[16,20,22,24,32,40,48,64,96,128,256]
files=[]
for kind,name in [('app','docapture'),('tray','docapture-tray')]:
    svg=read(f'packaging/{name}.svg'.encode(),None)
    if not svg: raise ValueError(name)
    for n in sizes:
        image=make(0,n,n)
        painter=context(image)
        scale(painter,n/48,n/48)
        path=f'src/ui/brand/{kind}{n}.png'
        if not render(svg,painter) or write(image,path.encode()): raise ValueError(path)
        files.append(path)
        bind(g,'cairo_destroy',None,P)(painter)
        bind(g,'cairo_surface_destroy',None,P)(image)
subprocess.run(['convert',*[f'src/ui/brand/app{n}.png' for n in [16,20,24,32,40,48,64,96,128,256]],'packaging/windows/docapture.ico'],check=True)
q=Path('src/ui.qrc')
s=''.join(line for line in q.read_text().splitlines(True) if 'ui/brand/' not in line)
q.write_text(s.replace('  </qresource>', ''.join(f'    <file>{f[4:]}</file>\n' for f in files)+'  </qresource>'))

# Android vector drawables and legacy mipmaps from the desktop path data.
import xml.etree.ElementTree as ET
import tempfile
android=Path("packaging/android")
res=android/"res"
paths=[p.attrib['d'] for p in ET.parse("packaging/docapture.svg").iter('{http://www.w3.org/2000/svg}path')]
paths.append("M29,24a5,5 0,1 0,-10 0a5,5 0,1 0,10 0z")
drawing='<g fill="none" stroke="#FFFFFF" stroke-width="1" stroke-linecap="round" stroke-linejoin="round">\n'+''.join(f'  <path d="{s}"/>\n' for s in paths)+'</g>'
def svg(bg,factor):
    shift=24*(1-factor)
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="48" height="48" viewBox="0 0 48 48">\n'
            + bg+f'\n<g transform="translate({shift:.4f} {shift:.4f}) scale({factor})">'+drawing+'</g>\n</svg>\n')
square='<rect width="48" height="48" fill="#000000"/>'
circle='<circle cx="24" cy="24" r="24" fill="#000000"/>'
(android/'docapture.svg').write_text(svg(square,1))
def xml(name,body):
    p=res/name
    p.parent.mkdir(parents=True,exist_ok=True)
    p.write_text('<?xml version="1.0" encoding="utf-8"?>\n'+body+'\n')
ns='xmlns:android="http://schemas.android.com/apk/res/android"'
def vector(n,body):
    return f'<vector {ns} android:width="{n}dp" android:height="{n}dp" android:viewportWidth="{n}" android:viewportHeight="{n}">\n{body}\n</vector>'
lines='\n'.join(f'    <path android:fillColor="#00000000" android:strokeColor="#FFFFFF" android:strokeWidth="1" android:strokeLineCap="round" android:strokeLineJoin="round" android:pathData="{path}"/>' for path in paths)
xml('drawable/ic_docapture.xml',vector(48,'    <path android:fillColor="#000000" android:pathData="M0,0H48V48H0Z"/>\n'+lines))
xml('drawable/ic_launcher_foreground.xml',vector(108,'  <group android:scaleX="1.46" android:scaleY="1.46" android:translateX="18.96" android:translateY="18.96">\n'+lines+'\n  </group>'))
xml('values/docapture_colors.xml','<resources><color name="docapture_black">#000000</color></resources>')
for suffix,bg,factor in [('',square,.82),('_round',circle,.66)]:
    xml(f'mipmap-anydpi-v26/ic_launcher{suffix}.xml',f'''<adaptive-icon {ns}>
  <background android:drawable="@color/docapture_black"/>
  <foreground android:drawable="@drawable/ic_launcher_foreground"/>
</adaptive-icon>''')
    with tempfile.TemporaryDirectory() as td:
        tmp=Path(td)/'icon.svg'
        tmp.write_text(svg(bg,factor))
        handle=read(os.fsencode(tmp),None)
        for density,n in [('mdpi',48),('hdpi',72),('xhdpi',96),('xxhdpi',144),('xxxhdpi',192)]:
            p=res/f'mipmap-{density}'/f'ic_launcher{suffix}.png'
            p.parent.mkdir(parents=True,exist_ok=True)
            image=make(0,n,n)
            painter=context(image)
            scale(painter,n/48,n/48)
            if not render(handle,painter) or write(image,os.fsencode(p)):raise ValueError(p)
            bind(g,'cairo_destroy',None,P)(painter)
            bind(g,'cairo_surface_destroy',None,P)(image)
