import { common } from '@kit.AbilityKit';
import { fileIo as fs } from '@kit.CoreFileKit';
import { BusinessError, zlib } from '@kit.BasicServicesKit';
import { window } from '@kit.ArkUI';
import { hilog } from '@kit.PerformanceAnalysisKit';
import sdl from 'libSDL3.so';
import acmain from 'libmain.so';

const DOMAIN = 0xD001;
const TAG = 'AC';
// rawDeltaX/Y reports hardware mouse counts, not screen pixels used before.
const MOUSE_RAW_SCALE = 1.0;

@Entry
@Component
struct Index {
  @State ready: boolean = false;
  @State status: string = 'Preparing game data...';
  private timerId: number = -1;
  private win: window.Window | null = null;
  private focused: boolean = true;
  private minimized: boolean = false;
  private windowId: number = -1;
  private desiredLock: boolean = false;
  private cursorLocked: boolean = false;
  private nextLockAttempt: number = 0;
  private desiredFullscreen: boolean = false;
  private lastRefullscreenMs: number = 0;

  aboutToAppear(): void {
    this.prepare();
  }

  aboutToDisappear(): void {
    if (this.timerId >= 0) {
      clearInterval(this.timerId);
      this.timerId = -1;
    }
    if (this.cursorLocked && this.windowId >= 0) {
      this.cursorLocked = false;
      acmain.setCursorLock(this.windowId, false);
    }
  }

  private log(msg: string): void {
    hilog.info(DOMAIN, TAG, '%{public}s', msg);
  }

  private async prepare(): Promise<void> {
    try {
      const ctx = this.getUIContext().getHostContext() as common.UIAbilityContext;
      const dir = `${ctx.filesDir}/ac`;
      const assetCheck = `${dir}/packages/misc/notexture.jpg`;
      if (!fs.accessSync(assetCheck)) {
        this.status = 'Extracting game data (first launch)...';
        this.log(`extracting game data to ${dir}`);
        if (!fs.accessSync(dir)) {
          fs.mkdirSync(dir, true);
        }
        const zipPath = `${ctx.filesDir}/acdata.zip`;
        await this.writeRawFile(ctx, 'acdata.zip', zipPath);
        await zlib.decompressFile(zipPath, dir);
        fs.unlinkSync(zipPath);
        if (!fs.accessSync(assetCheck)) {
          throw new Error('data extraction incomplete');
        }
      }
      acmain.setDataDir(dir);
      this.status = 'Starting game engine...';
      this.log('game data ready, starting native main');
      this.ready = true;
      await this.setupWindow(ctx);
    } catch (e) {
      const err = e as BusinessError;
      const msg = `init failed: ${err.code} ${err.message}`;
      this.status = msg;
      hilog.error(DOMAIN, TAG, '%{public}s', msg);
    }
  }

  private async writeRawFile(ctx: common.UIAbilityContext, name: string, destPath: string): Promise<void> {
    const content: Uint8Array = await ctx.resourceManager.getRawFileContent(name);
    const ab: ArrayBuffer = content.byteOffset === 0 && content.byteLength === content.buffer.byteLength
      ? content.buffer as ArrayBuffer
      : content.buffer.slice(content.byteOffset, content.byteOffset + content.byteLength);
    const f = fs.openSync(destPath, fs.OpenMode.CREATE | fs.OpenMode.READ_WRITE | fs.OpenMode.TRUNC);
    try {
      const step = 4 * 1024 * 1024;
      let off = 0;
      while (off < ab.byteLength) {
        const end = off + step < ab.byteLength ? off + step : ab.byteLength;
        const part = ab.slice(off, end);
        let w = 0;
        while (w < part.byteLength) {
          const n = fs.writeSync(f.fd, w === 0 ? part : part.slice(w));
          if (n <= 0) {
            throw new Error(`write raw file failed at ${off + w}`);
          }
          w += n;
        }
        off = end;
      }
    } finally {
      fs.closeSync(f.fd);
    }
  }

  private async setupWindow(ctx: common.UIAbilityContext): Promise<void> {
    try {
      const win = await window.getLastWindow(ctx);
      this.win = win;
      try {
        this.windowId = win.getWindowProperties().id;
        this.log(`window id = ${this.windowId}`);
      } catch (e) {
        const err = e as BusinessError;
        this.log(`getWindowProperties failed: ${err.code} ${err.message}`);
      }
      win.on('windowEvent', (ev: window.WindowEventType) => {
        this.onWindowEvent(ev);
      });
      this.timerId = setInterval(() => {
        this.pollRequests();
      }, 33);
    } catch (e) {
      const err = e as BusinessError;
      this.log(`window setup failed: ${err.code} ${err.message}`);
    }
  }

  private onWindowEvent(ev: window.WindowEventType): void {
    let focused = this.focused;
    let minimized = this.minimized;
    if (ev === window.WindowEventType.WINDOW_ACTIVE) {
      focused = true;
      minimized = false;
    } else if (ev === window.WindowEventType.WINDOW_INACTIVE) {
      focused = false;
    } else if (ev === window.WindowEventType.WINDOW_HIDDEN) {
      focused = false;
      minimized = true;
    } else if (ev === window.WindowEventType.WINDOW_SHOWN) {
      focused = true;
      minimized = false;
    } else {
      return;
    }
    if (focused === this.focused && minimized === this.minimized) {
      return;
    }
    this.focused = focused;
    this.minimized = minimized;
    if (!focused && this.cursorLocked) {
      // The system releases the cursor lock when the window loses focus.
      this.cursorLocked = false;
      if (this.windowId >= 0) {
        acmain.setCursorLock(this.windowId, false);
      }
    }
    sdl.reportWindowState(focused, minimized);
  }

  private pollRequests(): void {
    try {
      const mode = sdl.consumeWindowModeRequest();
      if (mode !== 0) {
        this.applyWindowMode(mode);
      }
      const req = sdl.consumeWindowSizeRequest();
      if (req > 0) {
        const w = req >>> 16;
        const h = req & 0xffff;
        this.applyWindowResize(w, h);
      }
      const lockReq = acmain.consumeCursorLockRequest();
      if (lockReq === 1) {
        this.desiredLock = true;
        this.nextLockAttempt = 0;
      } else if (lockReq === 2) {
        this.desiredLock = false;
      }
      this.updateCursorLock();
      if (this.desiredFullscreen) {
        this.keepFullscreen();
      }
    } catch (e) {
      const err = e as BusinessError;
      this.log(`pollRequests error: ${err.code} ${err.message}`);
    }
  }

  private updateCursorLock(): void {
    if (this.windowId < 0) {
      return;
    }
    if (this.desiredLock && this.focused && !this.minimized) {
      if (this.cursorLocked) {
        return;
      }
      const now = Date.now();
      if (now < this.nextLockAttempt) {
        return;
      }
      const ret = acmain.setCursorLock(this.windowId, true);
      if (ret === 0) {
        this.cursorLocked = true;
        hilog.warn(DOMAIN, TAG, 'cursor lock ok (window %{public}d)', this.windowId);
      } else {
        this.nextLockAttempt = now + 500;
        hilog.warn(DOMAIN, TAG, 'cursor lock failed: %{public}d', ret);
      }
    } else if (this.cursorLocked) {
      this.cursorLocked = false;
      const ret = acmain.setCursorLock(this.windowId, false);
      hilog.warn(DOMAIN, TAG, 'cursor unlock ret=%{public}d', ret);
    }
  }

  private onStackMouse(event: MouseEvent): void {
    if (!this.cursorLocked) {
      return;
    }
    const rdx = event.rawDeltaX ?? 0;
    const rdy = event.rawDeltaY ?? 0;
    if (rdx === 0 && rdy === 0) {
      return;
    }
    acmain.sendMouseDelta(rdx * MOUSE_RAW_SCALE, rdy * MOUSE_RAW_SCALE);
  }

  // Window-level ESC shortcut: claims the key before the system default
  // handling (which leaves the immersive window) and hands the press to the
  // game so its own ESC menus keep working.
  private onEscapeShortcut(): void {
    if (!this.ready) {
      return;
    }
    sdl.sendEscape();
  }

  // The system leaves the immersive maximized state when it handles ESC
  // itself; since the game still wants fullscreen, switch back. Throttled so a
  // window-manager animation does not cause repeated calls.
  private keepFullscreen(): void {
    const win = this.win;
    if (!win) {
      return;
    }
    let status: window.WindowStatusType = window.WindowStatusType.UNDEFINED;
    try {
      status = win.getWindowStatus();
    } catch (e) {
      return;
    }
    if (status !== window.WindowStatusType.FLOATING) {
      return;
    }
    const now = Date.now();
    if (now - this.lastRefullscreenMs < 800) {
      return;
    }
    this.lastRefullscreenMs = now;
    this.log('window left immersive fullscreen, restoring');
    this.enterFullscreen(win);
  }

  private enterFullscreen(win: window.Window): void {
    try {
      win.setWindowDecorVisible(false);
    } catch (e) {
      const err = e as BusinessError;
      this.log(`setWindowDecorVisible(false) failed: ${err.code} ${err.message}`);
    }
    win.maximize(window.MaximizePresentation.ENTER_IMMERSIVE_DISABLE_TITLE_AND_DOCK_HOVER).catch((err: BusinessError) => {
      this.log(`maximize failed: ${err.code} ${err.message}`);
    });
  }

  private applyWindowMode(mode: number): void {
    const win = this.win;
    if (!win) {
      return;
    }
    if (mode === 1) {
      this.desiredFullscreen = true;
      this.log('window mode -> fullscreen');
      this.enterFullscreen(win);
    } else if (mode === 2) {
      this.desiredFullscreen = false;
      this.log('window mode -> windowed');
      win.recover().then(() => {
        win.setWindowDecorVisible(true);
      }).catch((err: BusinessError) => {
        this.log(`recover failed: ${err.code} ${err.message}`);
        win.setWindowDecorVisible(true);
      });
    }
  }

  private applyWindowResize(w: number, h: number): void {
    const win = this.win;
    if (!win) {
      return;
    }
    const ui = this.getUIContext();
    const vw = Math.round(ui.px2vp(w));
    const vh = Math.round(ui.px2vp(h));
    this.log(`window resize -> ${w}x${h}px (${vw}x${vh}vp)`);
    win.resize(vw, vh).catch((err: BusinessError) => {
      this.log(`resize failed: ${err.code} ${err.message}`);
    });
  }

  build() {
    Stack() {
      if (this.ready) {
        XComponent({ id: 'SDL_XComponent', type: XComponentType.SURFACE, libraryname: 'SDL3' })
          .id('SDL_XComponent')
          .width('100%')
          .height('100%')
          .focusable(true)
          .defaultFocus(true)
      } else {
        Column() {
          Text(this.status)
            .fontSize(20)
            .fontColor(Color.White)
            .textAlign(TextAlign.Center)
            .padding(24)
        }
        .width('100%')
        .height('100%')
        .justifyContent(FlexAlign.Center)
      }
    }
    .width('100%')
    .height('100%')
    .backgroundColor(Color.Black)
    .onMouse((event: MouseEvent) => {
      this.onStackMouse(event);
    })
    .keyboardShortcut(FunctionKey.ESC, [], () => {
      this.onEscapeShortcut();
    })
  }
}
