# OrangeNX-recomp

**[English](#english) | [Português (PT-BR)](#português-pt-br)**

Native **Pokémon Sword 1.3.2 + DLCs** on **Orange Pi 5 Pro (RK3588S, Mali-G610 MP4)** via static recompilation. Fork of [`raulzrrs/swsh-recomp`](https://github.com/raulzrrs/swsh-recomp) (LAS Recomp base).

**No game files are included.** You must supply your own legally owned copy.

---

## English

### Status
Work in progress, already usable. The overworld runs at **1080p fullscreen** with **no visual glitches** on the `libmali` driver, with **working audio** and a **PS4 controller**.

- **30 FPS is only reached in KMSDRM fullscreen** (the only video mode that works reliably). Windowed X11 was tested and did not render live frames.
- **~28-30 FPS at 1080p** with `LARECOMP_FPS=35` as margin (GPU-bound). **30 FPS at 720p**. 60 FPS is not guaranteed on this hardware.
- Quality path: **SMAA + FSR3 + anisotropic 8**.

### Hardware
- **Orange Pi 5 Pro**: Rockchip **RK3588S**, **Mali-G610 MP4**, 8 GB RAM (4 GB also tested).
- CPU pinned to the 4 Cortex-A76 cores (`taskset -c 4-7`).
- **HDMI 1080p**; **PS4 controller** (no keyboard/mouse needed).

### Audio (fixed and confirmed)
Audio comes out on **HDMI** (`rockchip-hdmi0` / `HDMI-1`):

- `SDL_AUDIODRIVER=pipewire` with **`pipewire` + `pipewire-pulse` + `wireplumber`** running, and the HDMI sink set as default (`alsa_output.platform-hdmi0-sound.stereo-fallback`).
- **`libSDL3` must be built with `SDL_ALSA=ON` and `SDL_PIPEWIRE=ON`** (the default SDL3 build can end up with only `disk`/`dummy` audio drivers).
- `movie_audio = 1` in settings; `LARECOMP_AUDIO_GAIN` optionally adjusts gain.
- On ALSA alone the 6-channel HDMI device was rejected (`hardware parameter failed`), which is why PipeWire is used.

### Driver
- **Bundled:** `driver/mali-g29p1` - Mali-G610 `libMaliVulkan.so.1` + `libmali.so` + `mali.json`, **Vulkan 1.4.305**, plus `libmali_wrapper`. This is a **proprietary ARM Mali binary**.
- Also included: `libmali-valhall-g610-g24p0-x11-wayland-gbm` `.deb`.
- **MaliSX2** (open-source Mesa/Panfrost) was built and compared, but `libmali` gave the glitch-free result.

### Linux tested
- **Orange Pi 5 Pro**: `orange-pi-6.1-rk35xx` kernel, Panfork Mesa, Armbian/Ubuntu 22.04 style, `lightdm` (XFCE X11), KMSDRM, PipeWire.
- **Build host**: CachyOS.
- **Not tested**: Wayland, other SoCs/distros, Shield, other game versions.

### How to use
1. **Build** on aarch64 Linux: `make` (needs SDL3, Vulkan, shaderc; `SHADERC=-lshaderc_shared`, `DEPS=...`).
2. Generate the game library from **your own** Sword 1.3.2 + DLCs dump (`make gen`). Nothing is shipped: no game, keys, `extracted/`, `generated/`, shader cache or logs.
3. Run **`scripts/run-orangepi.sh`**: single instance, stops and restores `lightdm`, pins the A76 cores, uses the bundled driver, KMSDRM fullscreen, 1080p, `LARECOMP_FPS=35`, quality settings.
4. Fullscreen only. **Never run two instances**, and don't attach a debugger to a live one. Saves are preserved.

### Settings used
720p/1080p `render_height`, `aa=smaa`, `upscaler=fsr3`, `aniso=8`, `shadow_res`; `LARECOMP_FPS=35`, `LARECOMP_FPS60=0`, `LARECOMP_SYNC_FLUSH=0`, `LARECOMP_VK_SUBS=128`, `LARECOMP_PASS_SKIP_BARRIER=1`, `LARECOMP_VK_UBO_DIRECT=1`, `LARECOMP_VK_PASS_RESTART=1`, `LARECOMP_NVN_BARRIER=0`, `LARECOMP_VK_OPT=1`, `LARECOMP_RENDER_THREAD=1`.

### Changes vs upstream
- Renderer synchronization fix in `nvnSyncWait` (`runtime/nvn/objects.c`): drains the render thread and flushes the renderer by default; `LARECOMP_SYNC_FLUSH=0` restores the old behaviour.
- `LARECOMP_CHAIN` instrumentation for A/B testing the full chain.
- KMSDRM fullscreen packaging, bundled driver, launcher wrapper and `scripts/run-orangepi.sh`.
- HDMI audio output configuration via PipeWire.

### Legal
- No Pokémon game, ROM, `romfs`, `exefs`, keys, `extracted`, `generated`, shader cache or debug logs are included. Sword 1.3.2 + DLCs must be yours.
- Upstream license preserved. The bundled Mali driver is a proprietary ARM binary, not relicensed here - check ARM's terms.
- "Pokémon" and "Sword" are trademarks of Nintendo / Creatures / GAME FREAK.

---

## Português (PT-BR)

### Status
Em andamento, já utilizável. Overworld em **1080p fullscreen** **sem glitches visuais** no driver `libmali`, **com áudio** e **controle PS4** funcionando.

- **30 FPS só é alcançado em KMSDRM fullscreen** (único modo de vídeo que funciona de forma confiável). X11 em janela foi testado e não rendeu quadros.
- **~28-30 FPS em 1080p** com `LARECOMP_FPS=35` de margem (limitado pela GPU). **30 FPS em 720p**. 60 FPS não é garantido neste hardware.
- Qualidade: **SMAA + FSR3 + anisotrópico 8**.

### Hardware
- **Orange Pi 5 Pro**: Rockchip **RK3588S**, **Mali-G610 MP4**, 8 GB RAM (4 GB também testado).
- CPU fixada nos 4 núcleos Cortex-A76 (`taskset -c 4-7`).
- **HDMI 1080p**; **controle PS4** (sem teclado/mouse).

### Áudio (corrigido e confirmado)
O som sai pelo **HDMI** (`rockchip-hdmi0` / `HDMI-1`):

- `SDL_AUDIODRIVER=pipewire` com **`pipewire` + `pipewire-pulse` + `wireplumber`** rodando, e o sink HDMI como padrão (`alsa_output.platform-hdmi0-sound.stereo-fallback`).
- **`libSDL3` precisa ser compilada com `SDL_ALSA=ON` e `SDL_PIPEWIRE=ON`** (a build padrão pode ficar só com áudio `disk`/`dummy`).
- `movie_audio = 1`; `LARECOMP_AUDIO_GAIN` ajusta o ganho.
- Só com ALSA o dispositivo HDMI de 6 canais era rejeitado (`hardware parameter failed`), por isso PipeWire.

### Driver
- **Incluído:** `driver/mali-g29p1` - `libMaliVulkan.so.1` + `libmali.so` + `mali.json`, **Vulkan 1.4.305**, + `libmali_wrapper`. **Binário proprietário ARM Mali.**
- Também incluso: `.deb libmali-valhall-g610-g24p0-x11-wayland-gbm`.
- **MaliSX2** (Mesa/Panfrost open-source) foi compilado e comparado, mas o `libmali` deu o resultado sem glitches.

### Linux testado
- **Orange Pi 5 Pro**: kernel `orange-pi-6.1-rk35xx`, Panfork Mesa, estilo Armbian/Ubuntu 22.04, `lightdm` (XFCE X11), KMSDRM, PipeWire.
- **Host de build**: CachyOS.
- **Não testado**: Wayland, outros SoCs/distros, Shield, outras versões do jogo.

### Como usar
1. **Compile** no aarch64 Linux: `make` (SDL3, Vulkan, shaderc; `SHADERC=-lshaderc_shared`, `DEPS=...`).
2. Gere a biblioteca do jogo da **sua própria** cópia Sword 1.3.2 + DLCs (`make gen`). Nada é distribuído: sem jogo, keys, `extracted/`, `generated/`, cache ou logs.
3. Rode **`scripts/run-orangepi.sh`**: uma instância, pausa/restaura o `lightdm`, fixa os A76, usa o driver incluído, KMSDRM fullscreen, 1080p, `LARECOMP_FPS=35`, qualidade.
4. Sempre fullscreen. **Nunca duas instâncias**, e sem debugger na sessão viva. Saves preservados.

### Configurações usadas
720p/1080p `render_height`, `aa=smaa`, `upscaler=fsr3`, `aniso=8`, `shadow_res`; `LARECOMP_FPS=35`, `LARECOMP_FPS60=0`, `LARECOMP_SYNC_FLUSH=0`, `LARECOMP_VK_SUBS=128`, `LARECOMP_PASS_SKIP_BARRIER=1`, `LARECOMP_VK_UBO_DIRECT=1`, `LARECOMP_VK_PASS_RESTART=1`, `LARECOMP_NVN_BARRIER=0`, `LARECOMP_VK_OPT=1`, `LARECOMP_RENDER_THREAD=1`.

### Mudanças vs upstream
- Correção de sincronização em `nvnSyncWait` (`runtime/nvn/objects.c`): por padrão drena a render thread e dá flush no renderer; `LARECOMP_SYNC_FLUSH=0` volta ao comportamento antigo.
- Instrumentação `LARECOMP_CHAIN` para A/B da cadeia completa.
- Empacotamento KMSDRM fullscreen, driver incluído, launcher e `scripts/run-orangepi.sh`.
- Configuração de áudio HDMI via PipeWire.

### Direitos
- Sem jogo/ROM/`romfs`/`exefs`/keys/`extracted`/`generated`/cache/logs. **Sword 1.3.2 + DLCs precisam ser suas.**
- Licença upstream preservada. O driver Mali incluído é binário proprietário da ARM, não relicenciado aqui - verifique os termos da ARM.
- "Pokémon" e "Sword" são marcas de Nintendo / Creatures / GAME FREAK.
