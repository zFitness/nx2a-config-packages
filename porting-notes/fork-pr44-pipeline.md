# fork PR #44 (It Takes Two): porter/pipeline.py 合并冲突

PR 基于 5824b8f6，其 pipeline.py 增量与本线（手机管线）冲突，未入包。
以下是 PR 相对其 merge-base 的增量，供手工移植：

```diff
diff --git a/porter/pipeline.py b/porter/pipeline.py
index 8b133bd2..cc972d8d 100644
--- a/porter/pipeline.py
+++ b/porter/pipeline.py
@@ -421,7 +421,6 @@ class Port:
             self.check_graphics()
             self.fps_unlock()
             self.rewrite()
-            if o.install: self.pull_captures()
             self.shaders()
             self.host()
             self.apk()
@@ -868,6 +867,7 @@ class Port:
 
     # ---- Unreal Engine shader code archives decoded with the game's own Oodle (the Mac does it in decode_ue_shaders) ----
     UE_ROUNDS = 4
+    UE_PROGRAM_SECS = 150   # the longest run-time shader capture: the game creates its programs in the first seconds of boot and keeps rendering afterwards
     def device_ue(self):
         """Unreal Engine keeps its shaders in shader code archives that only the game's own Oodle decodes: in its paks (version 11; each shader Oodle-compressed, Octopath Traveler 0), or
         in IoStore containers (Unreal Engine 5.6, FINAL FANTASY RESONANCE: shader libraries whose shader groups are Oodle-compressed as wholes, 5,919 groups in 64 KB container blocks
@@ -880,7 +880,7 @@ class Port:
         the streams it has and asks the decoder for the rest only"""
         import hashlib
         import struct
-        todo = {v: self.dirs[v] for v in self.versions if not ((self.dirs[v] / 'ue_shaders/stamp').exists() and (self.dirs[v] / 'ue_shaders/stamp').read_text() == nsp.ue_stamp(self.dirs[v]))}
+        todo = {v: self.dirs[v] for v in self.versions if not self.ue_done(self.dirs[v])}
         if not todo: return
         PROG.add(1); PROG.stage('UE shader decode', step='the shader code archives')
         tmp = self.work / 'tmp/ue'; total = 0
@@ -920,7 +920,9 @@ class Port:
                 say(f'{v}: round {rnd + 1}: {got:,} of {len(want):,} Oodle streams decoded {self.oodle_where}')
                 if not got: raise BuildError(f"{v}: the game's Oodle decoder decoded none of {len(want):,} streams (see {self.logs / 'android_oodle_job.log'})")
             else: raise BuildError(f'{v}: the Unreal shader code archives still need Oodle streams after {self.UE_ROUNDS} rounds')
-            if not listing: raise BuildError(f'the RomFS has Unreal paks, but none under {d / "RomFS"} holds a shader code archive: where the shaders are has to be found first')
+            if uepak.form(listing) == 'inline':
+                # no shader code archive and no IoStore shader library: the shaders are inline in the cooked packages (It Takes Two)
+                self.device_ue_inline(d, v); self.device_ue_programs(d, v); continue
             if n:   # Oodle-compressed shaders in the paks' archives (Octopath Traveler 0): uepak.job's own job file
                 PROG.set(step=f"{v}: {n:,} shaders with the game's decoder {self.oodle_where}")
                 self.oodle_job(jd / 'oodle.job', jd / 'oodle.job.out')   # (finish reads job.json and the output only)
@@ -932,6 +934,91 @@ class Port:
             total += n + sum(x['shaders'] for x in listing if x['compression'] == 'IoStore, decoded')
         nsp.rmtree(tmp)
         PROG.end(f'{total:,} shaders decoded {self.oodle_where}')
+    UE_INLINE_BYTES = 512 << 20   # the raw bytes of one batch of cooked packages: the decoder's answer is that big, and the phone has no room for much more
+    def ue_done(self, d):
+        """The Unreal shaders of this version are decoded already: the stamp says which files they were decoded from (the form decides which folder holds it: the shader code
+        archives of the paks, or the cooked packages that hold the records inline)"""
+        for sub in ('ue_shaders', 'ue_inline', 'ue_programs'):
+            p = d / sub / 'stamp'
+            if p.exists() and p.read_text() == nsp.ue_stamp(d): return True
+        return False
+    def ue_program_host(self):
+        """The host as an executable with the Vulkan graphics: the capture needs the game's own NVN programs, so the null device (the GLSLC capture's host) is of no use"""
+        out = self.aw / ('host-ueprog-debug' if self.o.debug else 'host-ueprog')
+        PROG.set(step='building the host for the run-time shader capture')
+        nsp.run([PY, DM / 'android/build.py', '--game', self.g.id, '--ndk', self.tools['ndk'], '--out', out, '--exe', '--jobs', str(self.o.jobs)] + ([] if self.o.debug else ['--release']),
+                self.logs / 'android_ueprog_host.log', env=self.env)
+        return out / 'dmhost'
+    def device_ue_programs(self, d, v):
+        """The programs the game hands the NVN driver at run time, captured here (the phone app's porter IS the device, so the game runs here): Unreal Engine 4.27 keeps its
+        shaders inline in the cooked packages (device_ue_inline) and expands them into the driver's form when it creates the program, so the programs are the form the translation
+        chain takes, while the records are the engine's own compact form. The host writes every program it is given to <DM_ROOT> (DM_NVN_SHDUMP, hle_nvn.c), and the split reads
+        them from <version dir>/ue_programs.
+
+        Only the programs the game creates while it runs are captured: the shaders of the scene it starts in (It Takes Two's title screen: 1,567 programs - 820 pixel, 77 vertex,
+        670 compute). The shaders of the scenes that follow are captured by running the game again"""
+        out = d / 'ue_programs.partial'; nsp.rmtree(out); out.mkdir(parents=True)
+        run = self.work / 'tmp/ue_programs'; nsp.rmtree(run); run.mkdir(parents=True)
+        for s in ('save', 'temp'): (run / s).mkdir(parents=True)
+        host = self.ue_program_host()
+        os.chmod(host, 0o755)   # a file the App unpacked is not executable: the phone's own exec bit
+        env = dict(self.env, DM_ROOT=str(run), DM_ROMFS=str(d / 'RomFS'), DM_SAVE=str(run / 'save'), DM_TEMP=str(run / 'temp'), DM_NVN_SHDUMP=str(run))
+        env.pop('LD_LIBRARY_PATH', None)   # the guest's glibc libraries are none of the bionic host's business: its own are in /system/lib64
+        log = self.logs / 'android_ue_programs.log'
+        say(f'booting {self.app_name} to capture the programs it hands the driver (up to {self.UE_PROGRAM_SECS} s)')
+        t0 = time.time()
+        with open(log, 'w') as f:
+            p = subprocess.Popen([str(host), str(self.patched)], env=env, stdout=f, stderr=subprocess.STDOUT)
+            try:
+                while p.poll() is None and time.time() - t0 < self.UE_PROGRAM_SECS: time.sleep(1)
+            finally:
+                if p.poll() is None:   # the host's graceful exit (SIGTERM), a kill 5 s later
+                    p.terminate()
+                    try: p.wait(5)
+                    except subprocess.TimeoutExpired: p.kill(); p.wait()
+        progs = sorted(run.glob('program_*.bin'))
+        if not progs: raise BuildError(f'{self.app_name} handed the driver no program in {self.UE_PROGRAM_SECS} s (see {log})')
+        for pr in progs: shutil.move(str(pr), str(out / pr.name))
+        (out / 'stamp').write_text(nsp.ue_stamp(d))
+        nsp.swap_in(out, d / 'ue_programs'); nsp.rmtree(run)
+        say(f'{v}: {len(progs):,} programs captured (the shaders the game creates while it runs)')
+    def device_ue_inline(self, d, v):
+        """The shaders are inline in the cooked packages (It Takes Two: the pak holds no shader code archive and no IoStore shader library, every shader sits in the .uexp file
+        that needs it, and the engine's global shaders in the global shader cache). The packages that can hold records are decoded with the game's own Oodle (on the device, or
+        here on the phone app) and the ones that hold records are written to <version dir>/ue_inline, where the split reads them. The Oodle-compressed .uexp files of that pak
+        are 10 GB, which does not fit on the phone at once, so they go in batches; the packages that hold no record are dropped (most of them are lighting and geometry
+        data). A package that is stored or zlib-compressed is read here, without the game's decoder"""
+        romfs = d / 'RomFS'
+        out = d / 'ue_inline.partial'; nsp.rmtree(out)
+        tmp = self.work / 'tmp/ue_inline'; nsp.rmtree(tmp); tmp.mkdir(parents=True)
+        kept, raw = 0, 0
+        for pak in uepak.unreal_paks(str(romfs), legacy=False):
+            pk = uepak.Pak(pak)
+            rel = os.path.relpath(pak, str(romfs))
+            batch, size = [], 0
+            for name in uepak.inline_files(pk):
+                e = pk.entry(name)
+                if e['method'] != 'Oodle':
+                    data = pk.read(name)   # stored or zlib: read here
+                    if b'LSLG' in data:
+                        path = out / rel / name; path.parent.mkdir(parents=True, exist_ok=True); path.write_bytes(data); kept += 1
+                    continue
+                batch.append(name); size += e['raw']; raw += e['raw']
+                if size >= self.UE_INLINE_BYTES:
+                    kept += self.ue_inline_batch(pak, pk, batch, out / rel, tmp, v); batch, size = [], 0
+            if batch: kept += self.ue_inline_batch(pak, pk, batch, out / rel, tmp, v)
+        (out / 'stamp').write_text(nsp.ue_stamp(d))
+        nsp.swap_in(out, d / 'ue_inline'); nsp.rmtree(tmp)
+        say(f'{v}: {kept:,} cooked packages hold shader records ({raw / 2**30:.1f} GB decoded {self.oodle_where})')
```
