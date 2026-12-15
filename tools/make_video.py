#!/usr/bin/env python3
"""Render the demo video: Playwright frames + piper TTS voiceover + ffmpeg.
usage: make_video.py OUT.mp4 [--voice /path/voice.onnx]
Reads tools/video_script.json and the web/ demo (served locally)."""
import asyncio, json, os, subprocess, sys, wave, shutil, http.server, threading, functools
from playwright.async_api import async_playwright
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = sys.argv[1]
VOICE = sys.argv[sys.argv.index('--voice')+1] if '--voice' in sys.argv else '/tmp/voice/v.onnx'
W = os.path.join(ROOT, 'build_video'); shutil.rmtree(W, ignore_errors=True); os.makedirs(W)
segs = json.load(open(os.path.join(ROOT,'tools/video_script.json')))['segments']
FPS = 10
# 1. voiceover
for s in segs:
    wav = os.path.join(W, s['id']+'.wav')
    subprocess.run([sys.executable,'-m','piper','-m',VOICE,'-f',wav,'--length-scale','1.08'], input=s['say'].encode(), check=True, stderr=subprocess.DEVNULL)
    with wave.open(wav) as w: s['dur'] = w.getnframes()/w.getframerate() + 0.7
print({s['id']: round(s['dur'],1) for s in segs}, 'total', round(sum(s['dur'] for s in segs),1))
# 2. server
h = functools.partial(http.server.SimpleHTTPRequestHandler, directory=os.path.join(ROOT,'web'))
h.log_message = lambda *a, **k: None
srv = http.server.ThreadingHTTPServer(('127.0.0.1', 8791), h); threading.Thread(target=srv.serve_forever, daemon=True).start()
async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(args=["--use-gl=swiftshader","--enable-unsafe-swiftshader","--ignore-gpu-blocklist"])
        pg = await b.new_page(viewport={"width":1280,"height":720})
        await pg.goto("http://127.0.0.1:8791/index.html"); await pg.wait_for_timeout(1500)
        await pg.evaluate("__wc.film(true)")
        concat = []; n = 0
        async def shot(dur):
            nonlocal n
            f = os.path.join(W, f'f{n:05d}.jpg'); n += 1
            await pg.screenshot(path=f, type='jpeg', quality=88)
            concat.append((f, dur))
        for s in segs:
            if s.get('card'):
                await pg.evaluate("h=>__wc.card(h)", s['card']); await pg.wait_for_timeout(150)
                await shot(s['dur'])
            else:
                await pg.evaluate("__wc.card(null)"); await pg.evaluate(f"__wc.setScenario('{s['scenario']}')")
                d = await pg.evaluate("__wc.dur()")
                steps = int(d/1000*FPS)
                for i in range(steps+1):
                    await pg.evaluate(f"__wc.setT({i*1000/FPS})")
                    await shot(1.0/FPS)
                hold = max(0.1, s['dur'] - (steps+1)/FPS)
                concat[-1] = (concat[-1][0], concat[-1][1] + hold)
        await b.close()
        return concat
concat = asyncio.run(main())
with open(os.path.join(W,'list.txt'),'w') as f:
    for fn, d in concat: f.write(f"file '{fn}'\nduration {d:.3f}\n")
    f.write(f"file '{concat[-1][0]}'\n")
# 3. audio: segments back to back, each padded to its dur
parts = []
for s in segs:
    pad = os.path.join(W, s['id']+'_p.wav')
    subprocess.run(['ffmpeg','-y','-loglevel','error','-i',os.path.join(W,s['id']+'.wav'),'-af',f"apad=whole_dur={s['dur']:.3f},aresample=44100",'-ac','1',pad], check=True)
    parts.append(pad)
with open(os.path.join(W,'a.txt'),'w') as f:
    for pth in parts: f.write(f"file '{pth}'\n")
subprocess.run(['ffmpeg','-y','-loglevel','error','-f','concat','-safe','0','-i',os.path.join(W,'a.txt'),os.path.join(W,'audio.wav')], check=True)
subprocess.run(['ffmpeg','-y','-loglevel','error','-f','concat','-safe','0','-i',os.path.join(W,'list.txt'),'-i',os.path.join(W,'audio.wav'),
    '-vf','fps=30,format=yuv420p','-c:v','libx264','-preset','veryfast','-crf','23','-c:a','aac','-b:a','128k','-shortest','-movflags','+faststart',OUT], check=True)
print('wrote', OUT)
