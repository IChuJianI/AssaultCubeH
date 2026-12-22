export const setDataDir: (dir: string) => void;
export const sendMouseDelta: (dx: number, dy: number) => void;
export const consumeCursorLockRequest: () => number;
export const setCursorLock: (windowId: number, locked: boolean) => number;
