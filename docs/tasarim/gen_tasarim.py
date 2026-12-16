import json,os
import os as _o
OUT=_o.path.join(_o.path.dirname(_o.path.abspath(__file__)),'canvas')
os.makedirs(OUT,exist_ok=True)
for f in os.listdir(OUT):
    if f.endswith('.dc.html'): os.remove(os.path.join(OUT,f))
IC=dict(
 sd='M8 3h7l4 4v13a1 1 0 0 1-1 1H8a1 1 0 0 1-1-1V4a1 1 0 0 1 1-1zM10 7v3M13 7v3M16 8v2',
 sdyok='M8 3h7l4 4v13a1 1 0 0 1-1 1H8a1 1 0 0 1-1-1V4a1 1 0 0 1 1-1zM10 7v3M13 7v3M16 8v2M3 3l18 18',
 wifi='M2 8.5a15 15 0 0 1 20 0M5 12a10 10 0 0 1 14 0M8.5 15.5a5 5 0 0 1 7 0M12 19h.01',
 bt='M7 7l10 10-5 5V2l5 5L7 17',
 gece='M21 12.8A9 9 0 1 1 11.2 3a7 7 0 0 0 9.8 9.8z',
 gunduz='M16 12a4 4 0 1 1-8 0a4 4 0 1 1 8 0zM12 2v2M12 20v2M4.9 4.9l1.4 1.4M17.7 17.7l1.4 1.4M2 12h2M20 12h2M4.9 19.1l1.4-1.4M17.7 6.3l1.4-1.4',
 mola='M4 9h13v5a5 5 0 0 1-5 5H9a5 5 0 0 1-5-5zM17 10h1.5a2.5 2.5 0 0 1 0 5H17M8 3.5c0 1.5 1 1.5 1 3M12 3.5c0 1.5 1 1.5 1 3',
 ayar='M15 12a3 3 0 1 1-6 0a3 3 0 1 1 6 0zM19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 1 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 1 1-4 0v-.09A1.65 1.65 0 0 0 9 19.4a1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 1 1-2.83-2.83l.06-.06A1.65 1.65 0 0 0 4.68 15a1.65 1.65 0 0 0-1.51-1H3a2 2 0 1 1 0-4h.09A1.65 1.65 0 0 0 4.6 9a1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 1 1 2.83-2.83l.06.06A1.65 1.65 0 0 0 9 4.68a1.65 1.65 0 0 0 1-1.51V3a2 2 0 1 1 4 0v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 1 1 2.83 2.83l-.06.06A1.65 1.65 0 0 0 19.4 9a1.65 1.65 0 0 0 1.51 1H21a2 2 0 1 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1z',
 geri='M15 5l-7 7 7 7', ileri='M9 5l7 7-7 7', kapat='M6 6l12 12M18 6L6 18',
 tema='M12 3a9 9 0 1 0 0 18c1.1 0 1.5-.8 1.5-1.6 0-.9-.6-1.4-.6-2.2 0-.9.7-1.6 1.6-1.6H16a5 5 0 0 0 5-5c0-4.2-4-7.6-9-7.6zM7.5 11.5h.01M10 7.5h.01M15 7.5h.01',
 ses='M4 9h4l5-4v14l-5-4H4zM16 9a4 4 0 0 1 0 6M18.5 6.5a8 8 0 0 1 0 11',
 kilit='M7 11h10a2 2 0 0 1 2 2v6a2 2 0 0 1-2 2H7a2 2 0 0 1-2-2v-6a2 2 0 0 1 2-2zM8 11V7a4 4 0 0 1 8 0v4',
 dil='M21 12a9 9 0 1 1-18 0a9 9 0 1 1 18 0zM3 12h18M12 3a14 14 0 0 1 0 18M12 3a14 14 0 0 0 0 18',
 zaman='M21 12a9 9 0 1 1-18 0a9 9 0 1 1 18 0zM12 7v5l3 2',
 hedef='M20 12a8 8 0 1 1-16 0a8 8 0 1 1 16 0zM15 12a3 3 0 1 1-6 0a3 3 0 1 1 6 0z',
 lastik='M21 12a9 9 0 1 1-18 0a9 9 0 1 1 18 0zM16 12a4 4 0 1 1-8 0a4 4 0 1 1 8 0z',
 tarih='M5 5h14a1 1 0 0 1 1 1v14a1 1 0 0 1-1 1H5a1 1 0 0 1-1-1V6a1 1 0 0 1 1-1zM4 10h16M8 3v4M16 3v4',
 guncel='M12 3v12M7 10l5 5 5-5M5 21h14',
 surum='M21 12a9 9 0 1 1-18 0a9 9 0 1 1 18 0zM12 11v6M12 7.5h.01',
 aktiv='M20 8a4 4 0 1 1-8 0a4 4 0 1 1 8 0zM13.2 10.8L4 20v1h3l1-1M7 17l2 2M9 15l2 2',
 sifirla='M3 12a9 9 0 1 0 3-6.7L3 8M3 3v5h5',
 ekran='M5 5h14a2 2 0 0 1 2 2v10a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V7a2 2 0 0 1 2-2zM12 5v14',
 carplay='M2 16a6 6 0 0 1 6 6M2 12a10 10 0 0 1 10 10M2 8V6a2 2 0 0 1 2-2h16a2 2 0 0 1 2 2v12a2 2 0 0 1-2 2h-6',
 tel='M7 2h10a2 2 0 0 1 2 2v16a2 2 0 0 1-2 2H7a2 2 0 0 1-2-2V4a2 2 0 0 1 2-2zM11 18h2',
)
NIGHT=dict(bg='radial-gradient(ellipse 560px 360px at 50% 40%,#0B0F16,#030507 78%)',flat='#05070A',fg='#FFFFFF',mute='#9AA4B2',line='#252C37',good='#34C759',panel='#1B222C',
 c1='#1A202B',c2='#0C1016',cb='#2B3341',sh='inset 0 1px 0 rgba(255,255,255,0.10),0 6px 10px -4px rgba(0,0,0,0.65)',surf='#10141A',warn='#FFB000')
DAY=dict(bg='#E4E8EC',flat='#E4E8EC',fg='#07090C',mute='#46505E',line='#C3CAD3',good='#178A3A',panel='#D0D7DF',
 c1='#FFFFFF',c2='#EEF1F5',cb='#C3CAD3',sh='0 4px 8px -4px rgba(20,30,40,0.25)',surf='#FFFFFF',warn='#B36B00')
TH=[
 ('turuncu-gece','TURUNCU · GECE',NIGHT,dict(acc='#FF8C00',txt='#FFA238',on='#0A0A0A',chip='#2A1C0A',glow='0 0 14px #FF8C0066'),'gece'),
 ('turuncu-gunduz','TURUNCU · GÜNDÜZ',DAY,dict(acc='#E57A00',txt='#A35400',on='#07090C',chip='#FFEBD2',glow='none'),'gunduz'),
 ('cyan-gece','CYAN · GECE',NIGHT,dict(acc='#00D7FF',txt='#3FE0FF',on='#00141A',chip='#06272F',glow='0 0 14px #00D7FF66'),'gece'),
 ('cyan-gunduz','CYAN · GÜNDÜZ',DAY,dict(acc='#00809D',txt='#006A82',on='#FFFFFF',chip='#D5F1F7',glow='none'),'gunduz'),
]
HEAD='''<!doctype html>
<html lang="tr">
<head>
<meta charset="utf-8">
<title>%s</title>
<script src="./support.js"></script>
</head>
<body>
<x-dc>
<helmet>
<link rel="stylesheet" href="https://fonts.googleapis.com/css2?family=Barlow:wght@500;600;700&family=Montserrat:wght@700&family=Saira+Condensed:wght@500;600;700&display=swap">
<style>
body{margin:0}
a{color:inherit}
</style>
</helmet>
'''
TAIL='''
</x-dc>
<script type="text/x-dc" data-dc-script data-props='{"$preview":{"width":854,"height":480}}'>
class Component extends DCLogic {
  renderVals() {
    return {};
  }
}
</script>
</body>
</html>
'''
def FN(key,i):
    return f'Ayarlar-{key}.dc.html' if i==0 else ('Ayarlar-Surus.dc.html' if i==1 else 'Ayarlar-Sistem.dc.html')
def svg(d,s,col,w=2,extra=''):
    return f'<svg {extra} width="{s}" height="{s}" viewBox="0 0 24 24" fill="none" stroke="{col}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="{d}"></path></svg>'
def card_css(t,extra=''):
    return f'background:linear-gradient(180deg,{t["c1"]},{t["c2"]});border:1.5px solid {t["cb"]};box-shadow:{t["sh"]};{extra}'
def logo(t,a,right=24,top=12):
    mark=f'<svg width="30" height="30" viewBox="0 0 30 30" role="img" aria-label="Trip Mate"><rect x="1" y="1" width="28" height="28" rx="8" fill="none" stroke="{a["acc"]}" stroke-width="2.4"></rect><path d="M8 20l5-10 4 7 2-3 3 6" fill="none" stroke="{a["acc"]}" stroke-width="2.4" stroke-linecap="round" stroke-linejoin="round"></path></svg>'
    return f'<div style="position:absolute;right:{right}px;top:{top}px;height:40px;display:flex;align-items:center;gap:8px;color:{t["fg"]}">{mark}<span style="font-family:Montserrat,sans-serif;font-size:24px;font-weight:700;letter-spacing:-0.5px;white-space:nowrap">Trip Mate</span></div>'
def round_btn(t,a,d,size,col=None,href=None,label=''):
    col=col or a['acc']
    inner=svg(d,int(size*0.5),col,2.2)
    st=f'width:{size}px;height:{size}px;box-sizing:border-box;border-radius:50%;border:1.5px solid {t["cb"]};background:radial-gradient(circle at 35% 28%,{t["c1"]},{t["c2"]});box-shadow:{t["sh"]};display:flex;align-items:center;justify-content:center;color:{t["fg"]}'
    if href: return f'<a href="{href}" aria-label="{label}" style="{st}">{inner}</a>'
    return f'<span role="img" aria-label="{label}" style="{st}">{inner}</span>'
def main(key,label,t,a,mode):
    bar=''.join([
      svg(IC['sdyok'],28,t['warn'],2.2,'role="img" aria-label="SD kart yok"'),
      svg(IC['wifi'],28,t['good'],2.2,'role="img" aria-label="Wi-Fi hazır"'),
      svg(IC['bt'],28,t['good'],2.2,'role="img" aria-label="Bluetooth bağlı"')])
    card=lambda href,d,title,sub,sel: f'''<a href="{href}" style="position:absolute;top:66px;width:402px;height:252px;box-sizing:border-box;border-radius:22px;{card_css(t,'border-color:%s;'%(a['acc'] if sel else t['cb']))}text-decoration:none;color:{t['fg']}">
<span style="position:absolute;left:20px;top:20px;width:84px;height:84px;border-radius:20px;background:{a['chip']};display:flex;align-items:center;justify-content:center">{svg(d,50,a['acc'],2)}</span>
<span style="position:absolute;right:20px;top:46px">{svg(IC['ileri'],32,t['mute'],2.6)}</span>
<span style="position:absolute;left:20px;bottom:20px;display:flex;flex-direction:column;gap:2px"><span style="font-size:40px;font-weight:700;letter-spacing:1px;white-space:nowrap">{title}</span><span style="font-size:24px;font-weight:600;color:{t['mute']};white-space:nowrap">{sub}</span></span></a>'''
    mola=f'''<span role="img" aria-label="Mola için kalan süre 60 dakika" style="width:112px;height:112px;box-sizing:border-box;border-radius:50%;border:1.5px solid {t['cb']};background:radial-gradient(circle at 35% 28%,{t['c1']},{t['c2']});box-shadow:inset 0 0 0 3px {a['acc']},{a['glow']};display:flex;flex-direction:column;align-items:center;justify-content:center">{svg(IC['mola'],26,a['acc'],2.2)}<span style="display:flex;align-items:baseline;gap:4px;color:{t['fg']}"><span style="font-family:'Saira Condensed',sans-serif;font-size:38px;font-weight:700;line-height:1">60</span><span style="font-size:20px;font-weight:700;color:{t['mute']}">dk</span></span></span>'''
    body=f'''<div style="position:relative;width:854px;height:480px;overflow:hidden;background:{t['bg']};color:{t['fg']};font-family:Barlow,sans-serif">
<div style="position:absolute;left:24px;top:14px;height:36px;display:flex;align-items:center;gap:16px">{bar}</div>
<div style="position:absolute;left:0;right:0;top:8px;text-align:center;font-family:'Saira Condensed',sans-serif;font-size:46px;font-weight:600;letter-spacing:1px;line-height:1.1">21:42</div>
{logo(t,a)}
<div style="position:absolute;left:24px;top:66px;width:0;height:0"></div>
{card('Mobil.dc.html',IC['carplay'],'Apple CarPlay','iPhone · kablosuz',True).replace('left:','left:24px;x:',1) if False else ''}
<div style="position:absolute;left:24px;top:0;width:402px;height:0">{card('Mobil.dc.html',IC['carplay'],'Apple CarPlay','iPhone · kablosuz',True)}</div>
<div style="position:absolute;left:428px;top:0;width:402px;height:0">{card('Mobil.dc.html',IC['tel'],'Android Auto','Android · kablosuz',False)}</div>
<div style="position:absolute;left:0;right:0;top:340px;height:112px;display:flex;align-items:center;justify-content:center;gap:26px">
{round_btn(t,a,IC['gunduz'],80,href='Parlaklik.dc.html',label='Parlaklık')}
{round_btn(t,a,IC[mode],80,label='Gece gündüz modu')}
{mola}
{round_btn(t,a,IC['ayar'],80,href='Ayarlar-%s.dc.html'%key,label='Ayarlar')}
</div>
</div>'''
    return HEAD%('Ana ekran '+label)+body+TAIL
def frame_header(t,a,title,back='Main.dc.html'):
    return f'''<a href="{back}" aria-label="Geri" style="position:absolute;left:24px;top:8px;width:84px;height:54px;box-sizing:border-box;border-radius:16px;background:{t['surf']};border:2px solid {t['line']};display:flex;align-items:center;justify-content:center">{svg(IC['geri'],30,t['fg'],2.6)}</a>
<div style="position:absolute;left:0;right:0;top:8px;height:54px;display:flex;align-items:center;justify-content:center;font-size:30px;font-weight:700;letter-spacing:3px">{title}</div>
{logo(t,a,24,11)}'''
def settings(key,label,t,a,tab=0,fname=None):
    names=['EKRAN','SÜRÜŞ','SİSTEM']
    tabs=''
    for i,n in enumerate(names):
        y=76+i*72
        if i==tab: bar=a['on']; bg=a['acc']; bd=a['acc']; fg=a['on']; pad=28
        else: bar='transparent'; bg=t['surf']; bd=t['line']; fg=t['fg']; pad=22
        tabs+=f'<a href="{FN(key,i)}" style="position:absolute;left:24px;top:{y}px;width:176px;height:64px;box-sizing:border-box;border-radius:16px;background:{bg};border:2px solid {bd};color:{fg};text-decoration:none;font-size:26px;font-weight:700;letter-spacing:2px;display:flex;align-items:center;padding-left:{pad}px"><span style="position:absolute;left:8px;top:14px;width:6px;height:32px;border-radius:3px;background:{bar}"></span>{n}</a>'
    c=a['txt']; g=t['good']
    T=[
     [('Tema Rengi',label.split(' · ')[0].title(),IC['tema'],c),('Menü Tipi','Sekmeli',IC['ekran'],c),('Gece Modu','20 - 07',IC['gece'],c),('Kısayol Tuşu','Aktif',IC['hedef'],g),('TM Kokpit','Açık',IC['hedef'],c)],
     [('Mola Hatırlatıcı','60 dk',IC['mola'],c),('Lastik Basıncı','TPMS',IC['lastik'],g)],
     [('Dil','Türkçe',IC['dil'],c),('Tarih','15.12.26',IC['tarih'],c),('Saat','24 saat',IC['zaman'],c),('Wi-Fi','Aktif',IC['wifi'],g),('Aktivasyon','Aktif',IC['aktiv'],g),('Fabrika Ayarları','Sıfırla',IC['sifirla'],c),('Güncelleme','SD kart',IC['guncel'],c),('Sistem Bilgisi','v0.1',IC['surum'],c),('SD Biçimlendir','SD yok',IC['sdyok'],t['warn'])]]
    tiles=T[tab]
    rows=(len(tiles)+2)//3
    th=116 if rows==3 else 120
    tl=''
    for i,(nm,val,d,col) in enumerate(tiles):
        x=(i%3)*(196+10); y=(i//3)*(th+8 if rows==3 else th+10)
        sel=(tab==0 and i==0)
        tl+=f'''<span style="position:absolute;left:{x}px;top:{y}px;width:196px;height:{th}px;box-sizing:border-box;border-radius:18px;background:{t['surf']};border:2px solid {a['acc'] if sel else t['line']}">
<span style="position:absolute;left:12px;top:10px;width:48px;height:48px;border-radius:12px;background:{a['chip']};display:flex;align-items:center;justify-content:center">{svg(d,28,a['acc'],2)}</span>
<span style="position:absolute;left:68px;top:10px;height:48px;display:flex;align-items:center;font-family:'Saira Condensed',sans-serif;font-size:28px;font-weight:700;color:{col};white-space:nowrap">{val}</span>
<span style="position:absolute;left:12px;top:{th-44}px;font-size:22px;font-weight:700;white-space:nowrap">{nm}</span></span>'''
    pb=a['acc']+'99'
    by=76+tab*72-6
    rad='0 22px 22px 22px' if tab==0 else '22px'
    body=f'''<div style="position:relative;width:854px;height:480px;overflow:hidden;background:{t['flat']};color:{t['fg']};font-family:Barlow,sans-serif">
{frame_header(t,a,'AYARLAR')}
<div style="position:absolute;left:206px;top:70px;width:624px;height:398px;box-sizing:border-box;border-radius:{rad};background:{t['panel']};border:2px solid {pb}"></div>
<div style="position:absolute;left:20px;top:{by}px;width:188px;height:76px;box-sizing:border-box;border-radius:22px 0 0 22px;background:{t['panel']};border:2px solid {pb}"></div>
<div style="position:absolute;left:205px;top:{by+3}px;width:6px;height:70px;background:{t['panel']}"></div>
{tabs}
<div style="position:absolute;left:216px;top:80px;width:608px;height:380px">{tl}</div>
</div>'''
    return HEAD%('Ayarlar '+label)+body+TAIL

def brightness(t,a,label,mode):
    h=main('x',label,t,a,mode)
    seg=''.join(f'<a href="Main.dc.html" aria-label="Parlaklık %{(i+1)*10}" style="flex:1;height:44px;border-radius:9px;background:{a["acc"] if i<5 else t["line"]}"></a>' for i in range(10))
    ov=f'''<a href="Main.dc.html" aria-label="Kapat" style="position:absolute;left:0;top:0;width:854px;height:480px;background:rgba(0,0,0,0.5)"></a>
<div style="position:absolute;left:24px;top:62px;width:806px;height:92px;box-sizing:border-box;border-radius:22px;{card_css(t,'border-color:%s;'%a['acc'])}display:flex;align-items:center;color:{t['fg']}">
<span style="width:92px;display:flex;align-items:center;justify-content:center">{svg(IC['gunduz'],40,a['acc'],2)}</span>
<span style="width:2px;height:48px;background:{t['cb']}"></span>
<span style="width:170px;padding-left:18px;display:flex;flex-direction:column;line-height:1"><span style="font-size:22px;font-weight:700;letter-spacing:2px;color:{t['mute']}">PARLAKLIK</span><span style="font-family:'Saira Condensed',sans-serif;font-size:46px;font-weight:600;margin-top:4px">%50</span></span>
<span style="flex:1;display:flex;gap:6px;align-items:center;padding-right:20px">{seg}</span></div>'''
    i=h.rfind('</div>\n</x-dc>')
    return h[:i]+ov+h[i:]
def mobil(t,a):
    c=lambda x,d,title,sub,sel:f'''<a href="CarPlay.dc.html" style="position:absolute;left:{x}px;top:76px;width:402px;height:208px;box-sizing:border-box;border-radius:22px;{card_css(t,'border-color:%s;'%(a['acc'] if sel else t['cb']))}text-decoration:none;color:{t['fg']}">
<span style="position:absolute;left:20px;top:18px;width:76px;height:76px;border-radius:18px;background:{a['chip']};display:flex;align-items:center;justify-content:center">{svg(d,44,a['acc'],2)}</span>
<span style="position:absolute;left:20px;bottom:18px;display:flex;flex-direction:column;gap:2px"><span style="font-size:38px;font-weight:700;letter-spacing:1px;white-space:nowrap">{title}</span><span style="font-size:24px;font-weight:600;color:{t['mute']};white-space:nowrap">{sub}</span></span></a>'''
    chip=lambda d,col,txt:f'<span style="display:flex;align-items:center;gap:10px;font-size:24px;font-weight:700;white-space:nowrap">{svg(d,28,col,2.2)}{txt}</span>'
    body=f'''<div style="position:relative;width:854px;height:480px;overflow:hidden;background:{t['bg']};color:{t['fg']};font-family:Barlow,sans-serif">
{frame_header(t,a,'MOBİL BAĞLANTI')}
{c(24,IC['carplay'],'Apple CarPlay','iPhone · kablosuz',True)}
{c(428,IC['tel'],'Android Auto','Android · kablosuz',False)}
<div style="position:absolute;left:24px;top:300px;width:806px;height:156px;box-sizing:border-box;border-radius:20px;{card_css(t)}padding:18px 22px;display:flex;flex-direction:column;justify-content:space-between">
<div style="display:flex;align-items:center;gap:34px">{chip(IC['bt'],t['good'],'Bluetooth · Hazır')}{chip(IC['wifi'],t['good'],'Wi-Fi · Hazır')}{chip(IC['tel'],t['warn'],'Telefon · Bekleniyor')}</div>
<span style="font-size:26px;font-weight:600;color:{t['mute']}">Telefonunuzun Bluetooth ayarlarından Trip Mate’i seçin.</span>
</div></div>'''
    return HEAD%('Mobil bağlantı')+body+TAIL
def carplay(t,a):
    body=f'''<div style="position:relative;width:854px;height:480px;background:#000000;color:#FFFFFF;font-family:Barlow,sans-serif;display:flex;align-items:center;justify-content:center">
<div style="display:flex;flex-direction:column;align-items:center;gap:8px"><span style="font-family:'Saira Condensed',sans-serif;font-size:40px;font-weight:600;letter-spacing:4px;color:#9AA4B2">CARPLAY VİDEO KATMANI</span><span style="font-size:26px;font-weight:500;color:#9AA4B2">Telefon görüntüsü tam ekran burada görünür.</span></div>
<a href="Main.dc.html" aria-label="CarPlay'den çık" style="position:absolute;right:12px;top:12px;width:124px;height:56px;box-sizing:border-box;border-radius:16px;background:{a['acc']};color:{a['on']};text-decoration:none;display:flex;align-items:center;justify-content:center;gap:8px;font-size:28px;font-weight:700;letter-spacing:1px">{svg(IC['kapat'],28,a['on'],2.6)}ÇIKIŞ</a></div>'''
    return HEAD%('CarPlay açıkken')+body+TAIL
boards={}
order=[]
X=lambda i:i*934
for i,(key,label,t,a,mode) in enumerate(TH):
    fn='Main.dc.html' if i==0 else f'Main-{key}.dc.html'
    open(f'{OUT}/{fn}','w').write(main(key,label,t,a,mode))
    boards[fn]=dict(x=X(i),y=280,w=854,h=480,title=f'Ana ekran · {label}',is_interactive=True); order.append(fn)
for i,(key,label,t,a,mode) in enumerate(TH):
    fn=f'Ayarlar-{key}.dc.html'
    open(f'{OUT}/{fn}','w').write(settings(key,label,t,a))
    boards[fn]=dict(x=X(i),y=840,w=854,h=480,title=f'Ayarlar · {label}',is_interactive=True); order.append(fn)
key,label,t,a,mode=TH[0]
open(f'{OUT}/Parlaklik.dc.html','w').write(brightness(t,a,label,mode)); boards['Parlaklik.dc.html']=dict(x=0,y=1960,w=854,h=480,title='Parlaklık · dokunmalı 10 adım (sürükleme yok)',is_interactive=True); order.append('Parlaklik.dc.html')
for j,fn in ((1,'Ayarlar-Surus.dc.html'),(2,'Ayarlar-Sistem.dc.html')):
    open(f'{OUT}/{fn}','w').write(settings(key,label,t,a,j))
    boards[fn]=dict(x=(0 if j==1 else 934),y=1400,w=854,h=480,title='Ayarlar · '+('SÜRÜŞ' if j==1 else 'SİSTEM')+' · turuncu gece',is_interactive=True); order.append(fn)
open(f'{OUT}/Mobil.dc.html','w').write(mobil(t,a)); boards['Mobil.dc.html']=dict(x=1868,y=1400,w=854,h=480,title='Mobil bağlantı · turuncu gece',is_interactive=True); order.append('Mobil.dc.html')
open(f'{OUT}/CarPlay.dc.html','w').write(carplay(t,a)); boards['CarPlay.dc.html']=dict(x=2802,y=1400,w=854,h=480,title='CarPlay açıkken (şeffaf katman)',is_interactive=True); order.append('CarPlay.dc.html')
# fix main: remove dead placeholder lines
for fn in os.listdir(OUT):
    if fn.startswith('Main'):
        p=f'{OUT}/{fn}'; s=open(p).read()
        s='\n'.join(l for l in s.split('\n') if l.strip()!='' and not l.startswith('<div style="position:absolute;left:24px;top:66px;width:0;height:0">') and l.strip()!='')
        open(p,'w').write(s)
cj=dict(v=3,createdOnFiles=dict(v=1,at='2026-12-15T12:10:00Z'),title='M535 Ride Play Basic V3 — TMOS ekranları 854×480',launch=dict(view='canvas'),pages=[],boards=boards,order=order,
 notes=dict(t1=dict(kind='title1',x=0,y=0,maxW=3736,text='M535 Ride Play Basic V3 · M669 Hibrit tema yapısı · 854×480 · gece/gündüz × turuncu/cyan')),designSystems=[])
json.dump(cj,open(f'{OUT}/canvas.json','w'),ensure_ascii=False,indent=1)
print(sorted(os.listdir(OUT)))
