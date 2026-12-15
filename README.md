# Forkgram Lite

**Forkgram Lite** is an **unofficial modified fork** of [Forkgram (`Forkgram/TelegramAndroid`)](https://github.com/Forkgram/TelegramAndroid), which itself is a fork of the official [Telegram for Android](https://github.com/DrKLO/Telegram) application.

Licensed under **GNU GPLv2** (see [`LICENSE`](LICENSE)). All source code, patches, and CI build scripts are published in full.

---

## Why Forkgram Lite Exists

Live profiling of stock Forkgram on a 2018 14nm Exynos 7885 (`SM-A750F`, `Mali-G71 MP2`, `arm64-v8a`, Android 15 / One UI 7) showed:
- Continuous `RenderThread` + UI thread + `mali-cmar-backe` + `surfaceflinger` load from live GPU blur/Liquid Glass shaders, AGSL wallpaper shaders, and an unconditional 60Hz `Choreographer60FpsContent` VSYNC loop.
- `KeepAliveJob` waking the device in the background (`12` cycles/hour observed in `dumpsys jobscheduler`) even with background restrictions.

Forkgram Lite keeps **full Telegram/Forkgram messaging, voice notes, media send/receive, calls, MTProto sync, and smooth 60fps list scrolling**, while eliminating idle GPU/CPU redraws and background wake bloat.

---

## What Changed (Clean, Rebase-Safe Commits)

1. **Side-by-side Identity & `arm64-v8a` Build (`brand`)**
   - Package ID `org.forkgram.lite` and app label `Forkgram Lite` — installs side-by-side with `org.forkgram.classic` / `org.forkclient.messenger` without touching existing data.
   - `TMessagesProj/build.gradle` and `TMessagesProj_App/build.gradle` honor `-Parm64-v8a` and optional `-PuseCcache=true`.
2. **Eliminate GPU Blur, Liquid Glass & AGSL Shaders (`perf(gpu)`)**
   - Disables `LiteMode.isBlurSupported()`, `FLAG_CHAT_BLUR`, and `FLAG_LIQUID_GLASS`; skips `DownscaleScrollableNoiseSuppressor` / `GlassSourceRenderNode` allocation in `DialogsActivity` & `ChatActivity`.
   - Routes `BlurredBackgroundDrawable` to crisp solid opaque fills (`ImplColor`) instead of translucent `RenderNode` passes.
   - Disables `BACKEND_AGSL` (`RuntimeShader`) in `MotionBackgroundDrawable`, `BlurBehindDrawable` CPU stack-blur passes, and `SuperRipple` (`SuperRippleFallback`).
3. **Zero Idle Redraws & Default Low Performance Class (`perf(render)`)**
   - Fixes `Choreographer60FpsContent` so it only schedules VSYNC callbacks when active drawables/views/callbacks exist (stops unconditional 60Hz idle spin).
   - Defaults all `LiteMode` presets (`PRESET_LOW/MEDIUM/HIGH`) to `0` and `BATTERY_*` thresholds to `100`, ignoring server `updatePresets` overrides.
   - Defaults `SharedConfig.measureDevicePerformanceClass()` to `PERFORMANCE_CLASS_LOW` (still overridable via Debug Menu), `useSurfaceInStories=false`, `photoViewerBlur=false`.
   - Respects `FLAG_ANIMATED_EMOJI_CHAT` in `AnimatedEmojiDrawable` and `FLAG_PARTICLES` in `SwapAnimatedEmojiDrawable` and `ChatMessageCell.summaryParticles`.
4. **Disable Background Wake Bloat by Default (`perf(bg)`)**
   - Defaults `pushService` / `keepAliveService` to `false` in `ApplicationLoader` and `NotificationsService`, and skips `KeepAliveJob.startJob()` when `pushService` is disabled (with a 15s cap if enabled).
   - Removes startup `WidgetSandboxSession.prewarmEngine` / `DictationLid.ensureOnStartup` `:widgets` process prewarm.
5. **Strip Stories & Stars/Gifts Startup Bloat (`perf(bloat)`)**
   - Disables automatic `StoriesController` fetching/preloading and story bar rendering.
   - Sets `DownloadController.canPreloadStories()` to `false`, disables story/video/music preloading in default presets, and defaults mobile preset to `defaultLow`.
   - Removes startup `TYPE_PREMIUM_STICKERS`, `checkFeaturedStickers`, `checkFeaturedEmoji`, `checkPremiumPromo`, `checkPremiumGiftStickers`, `checkTonGiftStickers`, `getAvailableEffects`, `BirthdayController.check`, `diceEmojies`, and `SelectAnimatedEmojiDialog.preload`.
6. **Cached `arm64-v8a` GitHub Actions Workflow (`ci`)**
   - `.github/workflows/build-lite.yml` builds `arm64-v8a` only on `ubuntu-24.04` with shallow checkout, NDK, `prebuild/lib/arm64-v8a`, Rust/Cargo, `~/.cache/ccache`, and Gradle `--build-cache` caching.
7. **GPLv2 & Maintenance Docs (`docs`)**
8. **Close Profile Blur Bypass, Scroll Overdraw & Ungated `RenderEffect`s (`perf(gpu)`)**
   - Closes `ProfileButtonsGlass` `captureIgnoresBlurSetting` bypass in `BaseFragmentSimpleGlass` and disables full-cell `DialogCell` `saveLayerAlpha` gradient ellipsizing on low perf class.
   - Gates `ProfileGalleryBlurView`, `ProfileMetaballView`, `BotFullscreenButtons`, `HintView2`, `GiftMarketMorphMenu`, `ProfileGooeyView`, `VoiceLiveOverlay`, `PhotoViewer`, and `PillBulletinLayout` on `LiteMode.isBlurSupported()`.
9. **Kill `SpoilerEffect2` GL Thread, Video/Avatar Leaks & Throttle Shimmers (`perf(render)`)**
   - Gates `SpoilerEffect2.supports()` on `FLAG_CHAT_SPOILER` (stops dedicated 60-120Hz EGL thread + `TextureView`), fixes `.webm` sticker repeat & round video autoplay leaks, gates `VectorAvatarThumbDrawable` hidden `.tgs` preload, disables 500ms `DialogsActivity.listViewTick`, and throttles `LoadingDrawable` (8fps) & `StatusDrawable` (6fps).
10. **Stop Periodic RPCs, `:widgets` Process & Dictation Auto-Downloads (`perf(bg)`)**
    - Defaults `AppGlobalConfig.keepAliveService` / `backgroundConnection` to `false`, disables `speechToTextAllowed()`, `AppUpdater` auto-checks, `checkPromoInfoInternal`, `getSponsoredMessages`, `FeedReports` telemetry, `checkMenuBots`, and hourly repeat-notification alarm.
    - Lengthens `loadAppConfig` to 6h (foreground only), drops 60m `loadWebBrowserConfig` polling, guards background `MyContentObserver` network wakeups, defaults `disableMessageWidgets=true`, and removes `WidgetEnginePreload` / `RefererReceiver` from `AndroidManifest.xml`.
11. **Cap Thread Pools, Scale Lottie Cache & Tune SQLite WAL (`perf(sys)`)**
    - Caps `RLottieDrawable` (2+1), `AnimatedFileDrawable` (2), `BitmapsCache` (2), and `DispatchQueuePoolBackground` (2, `NORM_PRIORITY`) pools; scales `ImageLoader.lottieMemCache` to RAM class; adds `PRAGMA synchronous = NORMAL` + `cache_size = -4000` (and `secure_delete = OFF` on `FilePathDatabase`); converts startup `.commit()` calls to `.apply()`.
12. **Kill `KeepAliveJob`, Instant Background Freeze & Final GPU FBO Polish (`perf(freeze)`)**
    - Hard-disables `KeepAliveJob` in code and `AndroidManifest.xml` (`android:enabled="false"`), permanently stops `NotificationsService` / `AppStartReceiver` / `ScreenReceiver` / `BatteryReceiver` background wakeups, and cuts `pushConnection` + `network` immediately across active accounts when `appResumeCount == 0` so Android 15 cgroup v2 freezes the cached process cleanly in RAM and relaunch resumes MTProto without contact-DB disk spikes.
    - Skips `BlurredBackgroundDrawable.drawRim()`, `BlurredBackgroundWithFadeDrawable` `saveLayerAlpha`, and `GlassTabView` `saveLayer`/`PAINT_CLEAR` offscreen FBOs when blur is off.
13. **Stop 60Hz VSYNC Cursor Wakeups & Scroll Glass Invalidations (`perf(render)`)**
    - Stops `EditTextBoldCursor` from routing 500ms cursor blinks into `Choreographer60FpsContent` (zero 60Hz VSYNC wakeups while idle in chat), gates `GlassEngine` scroll/animation invalidations when blur is disabled, forces transparent `BlurredBackgroundDrawable`/`BlurredBackgroundWithFadeDrawable` onto fast solid paths, and throttles auto-delete countdown timer updates to 60s when `>= 60s` remain.
14. **Eliminate Scroll & Transition `RenderTarget`/`StencilAttachment` Spikes (`perf(gpu)`)**
    - Disables `ActionBarLayout` `LAYER_TYPE_HARDWARE` swipe layers and full-screen rounded-corner `clipPath` during fragment transitions on low performance class, removes unconditional `ChatActivityEnterView` / `DialogCell` / collapsible-quote `ChatMessageCell` offscreen `saveLayerAlpha` FBOs and `clipPath` stencils, and replaces `RecyclerListView.getClipBackground()` `clipPath` + `drawRect` with direct `drawPath`.
15. **Cap RAM Caches & Evict on Background Trim (`perf(mem)`)**
    - Caps `ImageLoader` caches on low performance class (`maxSize=12`, `canForce8888=false`, `wallpaperMemCache=cacheSize/8`, `lottieMemCache=4 MB`) and includes `wallpaperMemCache` in `clearMemory()`.
    - Overrides `ApplicationLoader.onTrimMemory` to evict `ImageLoader` on `TRIM_MEMORY_UI_HIDDEN` and clear `Emoji.emojiBmp` + run `PRAGMA shrink_memory` across active accounts on `TRIM_MEMORY_BACKGROUND`; shrinks `MessagesStorage` SQLite `cache_size` to `-2000` (2 MB).
16. **Stop Remaining `ImplRenderNode`, Round-Video & `ActionBar` FBO Allocations (`perf(gpu)`)**
    - Updates `BlurredBackgroundDrawable.resolveImpl()` to force `ImplColor` even when `backgroundColor` has `alpha == 0` when blur is disabled, preventing `ImplRenderNode` (`BlurredNode`/`BlurredFill`) offscreen FBO allocations.
    - Guards round-video `ChatMessageCell` `saveLayerAlpha` on active transitions (`0f < progress < 1f`), fixes the duplicate collapsible-quote `saveLayerAlpha` / `GradientClip` in `drawAnimatedEmojiMessageText()`, and disables `ActionBar` `BackDrawable`/`MenuDrawable` `LAYER_TYPE_HARDWARE` FBOs on low performance class.

---

## GitHub Actions Secrets Setup

Never commit API credentials or release keystores. Configure these repository secrets in **Settings → Secrets and variables → Actions**:

| Secret | Required | Purpose |
|---|---|---|
| `APP_ID` | Recommended | Telegram API ID from [my.telegram.org](https://my.telegram.org) (defaults to `0` if unset) |
| `APP_HASH` | Recommended | Telegram API Hash from [my.telegram.org](https://my.telegram.org) (defaults to `0` if unset) |
| `RELEASE_KEYSTORE_BASE64` | Optional | Base64-encoded `.jks` keystore; if omitted, CI signs with `TMessagesProj/config/test.keystore` |
| `RELEASE_STORE_PASSWORD` | If keystore set | Keystore password |
| `RELEASE_KEY_ALIAS` | If keystore set | Key alias inside keystore |
| `RELEASE_KEY_PASSWORD` | If keystore set | Key password |

---

## Upstream Rebase Guide

Each optimization lives in a single self-contained commit on `lite`:

```bash
git remote add upstream https://github.com/Forkgram/TelegramAndroid.git   # once
git fetch upstream
git rebase upstream/dev
```

---

## Benchmark (`SM-A750F`, Exynos 7885, `Mali-G71 MP2`, Android 15)

| Metric | Stock `org.forkgram.classic` (v13.3.10.0, `speed-profile`) | `Forkgram Lite` (`org.forkgram.lite`, `speed`) |
|---|---|---|
| Idle static frames (awake foreground) | Continuous background redraws | `0` frames / 3s (`0.0 fps`) |
| `surfaceflinger` main thread CPU | `6.8%` | `3.8%` |
| `gfxinfo` janky frames | `5.11%` | `0.82%` (6.2× lower) |
| `gfxinfo` 50th / 90th / 95th / 99th frame ms | `18ms` / `34ms` / `36ms` / `77ms` | `21ms` / `31ms` / `32ms` / `40ms` |
| `gfxinfo` 50th / 90th / 95th / 99th GPU ms | `8ms` / `15ms` / `19ms` / `23ms` | `2ms` / `3ms` / `4ms` / `9ms` (4–5× faster) |
| `4950ms` GPU stalls | `36` | `0` (100% eliminated) |
| Scratch `RenderTarget` allocations | `30` (`25.3 MB` observed pre-AOT) | `0` |
| `KeepAliveJob` starts (~1h window) | `12` | `0` (permanently disabled) |
| Background idle CPU / TCP sockets | Active push/keepalive wakeups | `0%` CPU / `0` TCP sockets |
| RAM (`Total PSS` / `Private Dirty`, Round 3 -> 6) | `453.4 MB` / `344.9 MB` (pre-trim) | `285.9 MB` (`268.9 MB` bg) / `148.7 MB` bg |
| Battery `current_avg` / Temps (`BIG`/`G3D`/`bat`) | `-291 mA` / `45°C` / `41°C` / `33.7°C` | `-180 mA` / `36°C` / `35°C` / `30.6°C` |

> **Tip after sideloading:** Android runs freshly sideloaded APKs in `status=verify` (interpreter/JIT) until overnight `bg-dexopt`. For immediate native ARM64 AOT speed, run:
> ```bash
> adb shell cmd package compile -m speed-profile -f org.forkgram.lite
> ```

---

## Upstream Attribution & License

- Upstream Forkgram: https://github.com/Forkgram/TelegramAndroid
- Upstream Telegram for Android: https://github.com/DrKLO/Telegram
- License: [GNU General Public License v2.0](LICENSE)
