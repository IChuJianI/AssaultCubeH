import { abilityAccessCtrl, AbilityConstant, UIAbility, Want } from '@kit.AbilityKit';
import { hilog } from '@kit.PerformanceAnalysisKit';
import { i18n } from '@kit.LocalizationKit';
import { inputMethod } from '@kit.IMEKit';
import pointer from '@ohos.multimodalInput.pointer';
import sdl from 'libSDL3.so';

const DOMAIN = 0xD001;

interface PointerBridge {
  setPointerVisibleSync: (visible: boolean) => void;
}

export default class EntryAbility extends UIAbility {
  onCreate(want: Want, launchParam: AbilityConstant.LaunchParam): void {
    hilog.info(DOMAIN, 'AC/STARTUP', '%{public}s', 'Handing control from ArkTS to native SDL.');
    try {
      const pointerBridge: PointerBridge = {
        setPointerVisibleSync: (visible: boolean): void => {
          try {
            pointer.setPointerVisibleSync(visible);
          } catch (e) {
            hilog.error(DOMAIN, 'AC', 'setPointerVisibleSync(%{public}s) failed: %{public}s', String(visible), JSON.stringify(e));
          }
        },
      };
      // Hands the ability + helper objects to SDL3 native code, which then takes
      // over the UIAbility lifecycle methods (onWindowStageCreate etc.) itself.
      // The argument count must match what the native side expects.
      sdl.provideArkTSObjects(this, abilityAccessCtrl.createAtManager(), i18n.System,
        pointerBridge, inputMethod.getController());
    } catch (e) {
      hilog.error(DOMAIN, 'AC/STARTUP', 'provideArkTSObjects threw: %{public}s', JSON.stringify(e));
    }
  }
}
