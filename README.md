# OrangeNX-recomp

**[English](#english) | [Português (PT-BR)](#português-pt-br)**

**Work in progress — but usable.** Native **Pokémon Sword 1.3.2 + DLCs** on **Orange Pi 5 Pro (RK3588S, Mali-G610 MP4)** via static recompilation (fork of `raulzrrs/swsh-recomp`, LAS Recomp base). **No game files included; you must supply your own legally owned copy.** Tested only on **Pokémon Sword 1.3.2 + DLCs** (not Shield).

**Em andamento — mas já é utilizável.** `Pokémon Sword 1.3.2 + DLCs` nativo no **Orange Pi 5 Pro (RK3588S, Mali-G610 MP4)** por recompilação estática. **Sem arquivos de jogo; traga sua própria cópia legal.** Testado só com **Pokémon Sword 1.3.2 + DLCs** (não Shield).

---

## English

### Status
Work in progress, **already usable**. Playable overworld at **1080p fullscreen KMSDRM**, **no visual glitches** on the `libmali` driver, audio-capable, controller (PS4) working. **Not "60 FPS guaranteed":** on this hardware it's **~28-30 FPS at 1080p** (GPU-bound, per-draw cost), with `LARECOMP_FPS=35` as margin; **30 FPS at 720p** reached; no resolution upscaling tricks beyond FSR3+SMAA. Code-level renderer optimization toward 30/60 is ongoing. Honestly verified **numerically + on-screen**, not every frame audited.

### Hardware used
- **Orange Pi 5 Pro**: **Rockchip RK3588S**, **Mali-G610 MP4 (Valhall)**, 8GB RAM (also ~4GB tested). 
- CPU pinned to the **4 strong Cortex-A76** cores (`taskset -c 4-7`; not the A55 little cores). 
- **HDMI 1080p** (tested 1920x1080 + 1280x720 on 1920x1200 HDMI; DP not tested). **PS4 controller** (`gamepad`, `LARECOMP_NO_USER_INPUT=0`). No keyboard/mouse required. 
- **Bundled driver**: `driver/mali-g29p1` — **Mali-G610 `libMaliVulkan.so.1` + `libmali.so` + `mali.json`, Vulkan 1.4.305** + `libmali_wrapper`, **proprietary ARM Mali binary**; plus `libmali-valhall-g610-g24p0-x11-wayland-gbm_1.9-5+...arm64.deb`. **MaliSX2** (`libvulkan_malisx2.so`, open-source Panfrost, Mesa) also tested/compared. **Not included game content.**

### What was tested (and what wasn't)
- **Tested game:** `Pokémon Sword 1.3.2 + DLCs`. **Only this** — **not** Shield, not other versions.
- **Tested rendering:** `libmali` KMSDRM fullscreen (no glitch + life); MaliSX2 KMSDRM (glitch); `libmali` X11 + `libmali_wrapper` (windowed, no life); **720p/1080p**; `SMAA`+`FSR3`, `TAA`, `DLAA`(=TAA on non-RTX), `aniso 8/16`; `LARECOMP_FPS 30/35/60`; `FPS60`. **`aa=dlaa` not recommended on Mali** (needs RTX/NVIDIA).
- **A/B tested** (`LARECOMP_CHAIN` instrumentation, `scripts/ab-chain.sh`): full chain **Maxwell→SPIR-V→Vulkan→G610→HDMI**, MaliSX2 vs libmali; `nvnSyncWait→rt_drain+renderer_flush`.
- **My change:** `nvnSyncWait` (`objects.c`): `rt_drain()+renderer_flush()` default; `LARECOMP_SYNC_FLUSH=0` restores; + `LARECOMP_CHAIN`.
- **NOT tested / known limits:** **Wayland** (no compositor; `weston` can't install on Panfork Mesa; use KMSDRM); other SoCs/distros; `Shield`; pure `1.9-5` deb as system driver (`dpkg -i`) — **actual tested driver is `/opt/mali-g29p1` g29p1**; blob X11-windowed (no life); **no game files / shader cache / logs shipped.**

### Linux tested
- **Tested (Pi):** Orange Pi 5 Pro image **`orange-pi-6.1-rk35xx`** (6.1 rk35xx kernel), **Panfork Mesa `23.0.5-0ubuntu1~panfork`**, `lightdm` XFCE **X11** **and** **KMSDRM**, Armbian/Ubuntu-22.04-style; `pipewire`; `libmali-valhall-g610-g24p0-wayland-gbm 1.9-1` + `/opt/mali-g29p1` + `libmali_wrapper`; `rustc nightly` (for building **MaliSX2**, not required for `libmali`). 
- **Tested (host):** **CachyOS** (build/fork/packaging). 
- **Not tested:** **Wayland**, `weston`, other distros (`Arch`/`Fedora`/`Debian`/`Ubuntu` non-Orange), `RK3588` (non-S), other GPU, `nvngx`/RTX paths, `dpkg -i` system install of the newer `.deb`, macOS/Windows targets for this Mali path.

### How to use
1. **Build swsh-recomp** on aarch64 Linux (`make -j`, `SHADERC=-lshaderc_shared`, `DEPS=...`; needs SDL3, Vulkan, shaderc; `make gen` from **your own** Sword 1.3.2+DLCs dump; **nothing on /tmp**). 
2. Supply **your own** legally owned `Pokémon Sword 1.3.2` + DLCs; put extracted romfs/exefs where swsh-recomp expects (see upstream `docs/`). **No game, keys, `extracted/`, `generated/`, shader cache, or logs are included.** 
3. **`scripts/run-orangepi.sh`** (one instance; `lightdm` stopped + restored; `taskset -c 4-7`; uses **bundled `driver/mali-g29p1`** `VK_ICD_FILENAMES`; `SDL_VIDEODRIVER=kmsdrm`; `LARECOMP_WINDOW=1920x1080`; `LARECOMP_FPS=35`; `LARECOMP_FPS60=0`; `LARECOMP_SYNC_FLUSH=0`; `LARECOMP_VK_SUBS=128`; `LARECOMP_PASS_SKIP_BARRIER=1`; `LARECOMP_VK_UBO_DIRECT=1`; `LARECOMP_VK_PASS_RESTART=1`; `LARECOMP_NVN_BARRIER=0`; `LARECOMP_VK_OPT=1`; `LARECOMP_RENDER_THREAD=1`; `aa=smaa`+`upscaler=fsr3`+`aniso=8` via settings). 
4. **Fullscreen always.** **One `lasrecomp` only; never two; no debugger (`gdb`) on a live instance.** PS4 walks. Keep save. 

### Settings (quality) used
720p/1080p; `render_height`; **`aa=smaa`**, `upscaler=fsr3`, `aniso=8`, `shadow_res`; `LARECOMP_FPS=35`, `LARECOMP_FPS60=0`, `LARECOMP_SYNC_FLUSH=0`, `LARECOMP_VK_SUBS=128`, `LARECOMP_PASS_SKIP_BARRIER=1`, `LARECOMP_VK_UBO_DIRECT=1`, `LARECOMP_VK_PASS_RESTART=1`, `LARECOMP_NVN_BARRIER=0`, `LARECOMP_VK_OPT=1`, `LARECOMP_RENDER_THREAD=1`. 

### Changes vs upstream
`nvnSyncWait` fix; `LARECOMP_CHAIN`; `nvnSyncWait`/`nvnQueuePresentTexture` notes; kmsdrm `libmali` fullscreen packaging + bundled driver + `scripts/run-orangepi.sh`; **`nvnSyncWait` recompile on Pi.** 

### Copyright / legal
- **No `Pokémon` game, ROM, `romfs`, `exefs`, keys, `extracted`, `generated`, shader cache, or debug logs.** **Sword 1.3.2 + DLCs must be yours.** 
- Upstream swsh-recomp license preserved; **bundled Mali driver is proprietary ARM binary** (not relicensed here; check ARM Mali terms) / MaliSX2 Mesa (if used). **"Pokémon"/"Sword" are Nintendo/Creatures/GAME FREAK trademarks.** 

---

## Português (PT-BR)

### Status
Em andamento, **já utilizável.** Overworld jogável **1080p fullscreen KMSDRM**, **sem glitches visuais** no driver `libmali`, áudio capaz, **PS4** funcionando. **Não promete 60 FPS:** neste hardware ~**28-30 FPS em 1080p** (GPU limitado, custo por draw), `LARECOMP_FPS=35` de margem; **30 FPS em 720p** alcançado; FSR3+SMAA sem perder qualidade; otimização em código pra 30/60 segue. Verificado numericamente + na tela, sem auditar cada quadro.

### Hardware usado
- **Orange Pi 5 Pro**: **Rockchip RK3588S**, **Mali-G610 MP4 (Valhall)**, 8GB (4GB testado). 
- CPU **nos 4 A76 fortes** (`taskset -c 4-7`; não os A55). **HDMI 1080p** (1080p + 720p em 1920x1200; DP não testado). **Controle PS4**, `LARECOMP_NO_USER_INPUT=0`. Sem teclado/mouse. 
- **Driver incluído**: `driver/mali-g29p1` — `libMaliVulkan.so.1`+`libmali.so`+`mali.json`, **Vulkan 1.4.305** + `libmali_wrapper`, **binário proprietário ARM Mali**; +`.deb libmali-valhall-g610-g24p0-x11-wayland-gbm 1.9-5`. **MaliSX2** open-source testado/comparado. **Sem conteúdo de jogo.**

### Testado / não testado
- **Jogo:** `Pokémon Sword 1.3.2 + DLCs`. **Só isso**; não Shield, não outras versões. 
- **Render:** `libmali` KMSDRM fullscreen; MaliSX2; `libmali` X11; 720p/1080p; `SMAA`+`FSR3`, `TAA`, `DLAA`, `aniso 8/16`; `fps 30/35/60`, `FPS60`. **`aa=dlaa` não recomendado na Mali** (precisa RTX/NVIDIA). **A/B** `LARECOMP_CHAIN`, `ab-chain.sh`, cadeia `Maxwell→SPIR-V→Vulkan→G610→HDMI`. 
- **Mudança:** `nvnSyncWait` + `renderer_flush`, `SYNC_FLUSH=0`, `LARECOMP_CHAIN`. 
- **Não testado:** **Wayland** (`weston` não instala no Panfork; KMSDRM); outros SoCs/distros; Shield; `dpkg -i` da `.deb` nova (driver real testado = `/opt/mali-g29p1`); X11 com janela; **sem jogo/cache/logs.**

### Sistema Linux
- **Testado (Pi):** `orange-pi-6.1-rk35xx`, **Panfork Mesa**, `lightdm` XFCE X11 + KMSDRM, Ubuntu/Armbian 22.04, `pipewire`, `libmali...1.9-1`, `/opt/mali-g29p1`, `libmali_wrapper`, `rustc nightly`. **Host:** **CachyOS**. 
- **Não testado:** Wayland, `weston`, outras distros, RK3588 não-S, outra GPU, `dpkg -i`, macOS/Windows nesta rota Mali.

### Como usar
1. **Build no aarch64** (`make`, `SHADERC=-lshaderc_shared`, `DEPS`, SDL3/Vulkan/shaderc, `make gen` da **sua** cópia Sword 1.3.2+DLCs; nada em `/tmp`). 
2. **Sua** `Pokémon Sword 1.3.2` + DLCs legal; romfs/exefs onde o swsh-recomp espera. **Sem jogo/keys/`extracted`/`generated`/cache/logs.** 
3. **`scripts/run-orangepi.sh`** (uma instância; `lightdm` pausado+restaurado; `taskset -c4-7`; **driver `driver/mali-g29p1`** `VK_ICD_FILENAMES`; `kmsdrm`; `LARECOMP_WINDOW=1920x1080`; `LARECOMP_FPS=35`; `LARECOMP_FPS60=0`; `SYNC_FLUSH=0`; `SUBS=128`; `PASS_SKIP_BARRIER=1`; `UBO_DIRECT=1`; `PASS_RESTART=1`; `NVN_BARRIER=0`; `VK_OPT=1`; `RENDER_THREAD=1`; `aa=smaa`+`fsr3`+`aniso=8`). 
4. **Sempre fullscreen. Uma instância; nunca 2; sem `gdb`.** PS4 anda. Save preservado. 

### Qualidade
720p/1080p, `render_height`, `aa=smaa`, `upscaler=fsr3`, `aniso=8`, `shadow_res`, knobs `LARECOMP_*`. 

### Mudanças vs upstream
`nvnSyncWait`, `LARECOMP_CHAIN`, pacote kmsdrm `libmali` + driver incluído + `run-orangepi.sh`, recompilar no Pi. 

### Direitos
Sem Pokémon/ROM/jogo/keys/`extracted`/`generated`/cache/logs. **Sword 1.3.2+DLCs sua.** licença upstream preservada; **driver Mali binário proprietário ARM** (não relicenciado; ver ARM); MaliSX2 Mesa. **Pokémon/Sword marcas Nintendo/Creatures/GAME FREAK.** 

---

### Build MaliSX2 (optional, compared; not the libmali path)
rustup nightly + rustfmt; `ninja -C build`; clean stale `.rlib`; nothing in `/tmp`. **Not required for `libmali`.**
