import base64,json
s=open('src/ui.html').read();b=lambda f:base64.b64encode(open(f,'rb').read()).decode()
s=s.replace('@@BODY@@',b('assets/body.webp')).replace('@@SLIDE@@',b('assets/slide.webp')).replace('@@GEO@@',open('assets/geo.json').read())
open('build/ui.html','w').write(s);print(len(s))
