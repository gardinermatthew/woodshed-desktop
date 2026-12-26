# Bundles the rendered pictures into scripts the app loads before the Rig screen.
import base64,glob,os,json
d=os.path.dirname(os.path.abspath(__file__));out=[];cur={};n=0
def flush():
    global cur,n
    if cur:open(f'{d}/../build/art{len(out)}.js','w').write('if(window.top===window)window.__wsArt=Object.assign(window.__wsArt||{},'+json.dumps(cur)+');');out.append(1);cur={};n=0
for f in sorted(glob.glob(d+'/out/*.webp')):
    b=base64.b64encode(open(f,'rb').read()).decode()
    if n+len(b)>600000:flush()
    cur[os.path.basename(f)[:-5]]=b;n+=len(b)
flush();assert len(out)<=4,len(out)
for i in range(len(out),4):open(f'{d}/../build/art{i}.js','w').write(' ')
