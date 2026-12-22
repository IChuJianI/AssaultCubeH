import java.awt.BasicStroke;
import java.awt.Color;
import java.awt.Font;
import java.awt.Graphics2D;
import java.awt.Image;
import java.awt.RenderingHints;
import java.awt.font.FontRenderContext;
import java.awt.font.GlyphVector;
import java.awt.geom.Ellipse2D;
import java.awt.geom.Line2D;
import java.awt.geom.Path2D;
import java.awt.geom.Rectangle2D;
import java.awt.geom.RoundRectangle2D;
import java.awt.image.BufferedImage;
import java.io.File;
import javax.imageio.ImageIO;

/**
 * Composes the three AssaultCubeH PC promo images (1920x1080) in the HRA20K promo style.
 * Java2D port of HRA20K/tools/promo/make_promo.py (no Pillow on this host).
 * Screens are 3120x2080 captures of AssaultCubeH running on HarmonyOS 2in1 (3:2, fills the laptop screen).
 */
public class GenPromo {
    static final int W = 1920, H = 1080;
    static final int SCREEN_W = 1110, SCREEN_H = 740, FRAME_X = 715, FRAME_Y = 195;
    static final String PROJ = System.getProperty("ac.proj", System.getProperty("user.dir"));
    static final String SRC = PROJ + "/tools/promo/promo_src";
    static final String OUT = PROJ + "/store/promo";
    static final String FONT_PATH = "/system/fonts/HarmonyOS_Sans_SC.ttf";

    static final Color HEAD = new Color(244, 247, 252);
    static final Color HEAD_ACCENT = new Color(255, 184, 84);
    static final Color DESC = new Color(166, 176, 190);
    static final Color CHIP_BG = new Color(14, 13, 18);
    static final Color CHIP_LINE = new Color(52, 40, 30);
    static final Color CHIP_TEXT = new Color(224, 218, 208);
    static final Color CHECK_RING = new Color(150, 108, 56);
    static final Color CHECK_TEXT = new Color(204, 208, 216);
    static final Color EYEBROW = new Color(240, 176, 120);
    static final Color NOTE = new Color(150, 140, 130);

    static Font BASE;
    static final FontRenderContext FRC = new FontRenderContext(null, true, true);

    static class Spec {
        String name, screen, eyebrow, line1, line2, footer;
        String[] desc, chips, checks;

        Spec(String name, String screen, String eyebrow, String line1, String line2,
             String[] desc, String[] chips, String[] checks, String footer) {
            this.name = name; this.screen = screen; this.eyebrow = eyebrow;
            this.line1 = line1; this.line2 = line2; this.desc = desc;
            this.chips = chips; this.checks = checks; this.footer = footer;
        }
    }

    static final Spec[] SPECS = {
        new Spec("pc_01_multiplayer", "screen_multiplayer.jpg",
            "电脑端 · 鸿蒙原生", "经典枪战", "方块重燃",
            new String[] {"原版 AssaultCube 玩法与地图资源", "中文界面与全屏键鼠操作"},
            new String[] {"全屏沉浸", "中文界面", "键鼠操作"},
            new String[] {"原版地图、武器与音效资源", "中文菜单与游戏内提示", "2in1 全屏键鼠适配"},
            "鸿蒙电脑 · AssaultCubeH v1.0"),
        new Spec("pc_02_singleplayer", "screen_singleplayer.jpg",
            "电脑端 · 单人模式", "单人对战", "随时开练",
            new String[] {"团队死斗、手枪狂潮等多种机器人模式", "无需联网也能畅快对枪"},
            new String[] {"单人模式", "机器人对手", "离线畅玩"},
            new String[] {"多种机器人玩法与难度设置", "自定义地图与机器人数量", "中文菜单与游戏内提示"},
            "鸿蒙电脑 · AssaultCubeH v1.0"),
        new Spec("pc_03_battle", "screen_battle.jpg",
            "电脑端 · 经典对战", "原味战场", "热血对枪",
            new String[] {"快速移动、精准射击与战术配合", "完整还原 AssaultCube 1.3 体验"},
            new String[] {"实时对战", "原版武器", "多张地图"},
            new String[] {"原版武器、地图与音效资源", "团队死斗等经典玩法", "宽屏全屏沉浸战场"},
            "鸿蒙电脑 · AssaultCubeH v1.0"),
    };

    static Graphics2D newG(BufferedImage img) {
        Graphics2D g = img.createGraphics();
        g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);
        g.setRenderingHint(RenderingHints.KEY_STROKE_CONTROL, RenderingHints.VALUE_STROKE_PURE);
        g.setRenderingHint(RenderingHints.KEY_INTERPOLATION, RenderingHints.VALUE_INTERPOLATION_BICUBIC);
        g.setRenderingHint(RenderingHints.KEY_RENDERING, RenderingHints.VALUE_RENDER_QUALITY);
        g.setRenderingHint(RenderingHints.KEY_COLOR_RENDERING, RenderingHints.VALUE_COLOR_RENDER_QUALITY);
        return g;
    }

    static Font font(float size) {
        return BASE.deriveFont(size);
    }

    static float textWidth(String s, float size) {
        GlyphVector gv = font(size).createGlyphVector(FRC, s);
        return (float) gv.getLogicalBounds().getWidth();
    }

    // The variable font only exposes its default Regular (wght 400) instance to Java2D,
    // so heavier weights are synthesized by stroking the glyph outline.
    static void drawText(Graphics2D g, String s, float x, float y, float size, Color c, float stroke) {
        GlyphVector gv = font(size).createGlyphVector(FRC, s);
        java.awt.Shape sh = gv.getOutline(x, y);
        g.setColor(c);
        g.fill(sh);
        if (stroke > 0) {
            g.setStroke(new BasicStroke(stroke, BasicStroke.CAP_ROUND, BasicStroke.JOIN_ROUND));
            g.draw(sh);
        }
    }

    static void fillRound(Graphics2D g, float x, float y, float w, float h, float r,
                          Color fill, Color outline, float lw) {
        RoundRectangle2D.Float rr = new RoundRectangle2D.Float(x, y, w, h, r * 2, r * 2);
        if (fill != null) {
            g.setColor(fill);
            g.fill(rr);
        }
        if (outline != null) {
            g.setColor(outline);
            g.setStroke(new BasicStroke(lw));
            g.draw(rr);
        }
    }

    static BufferedImage makeBackground() {
        int sw = 480, sh = 320;
        BufferedImage small = new BufferedImage(sw, sh, BufferedImage.TYPE_INT_RGB);
        for (int y = 0; y < sh; y++) {
            for (int x = 0; x < sw; x++) {
                double nx = x / (double) sw, ny = y / (double) sh;
                double d1 = Math.hypot(nx - 0.72, (ny - 0.44) * 0.85);
                double d2 = Math.hypot(nx - 0.24, (ny - 0.52) * 0.7);
                double g1 = Math.pow(Math.max(0.0, 1.0 - d1 / 0.62), 2);
                double g2 = Math.pow(Math.max(0.0, 1.0 - d2 / 1.05), 2);
                int r = (int) Math.min(255, 5 + 46 * g1 + 8 * g2);
                int gr = (int) Math.min(255, 7 + 15 * g1 + 22 * g2);
                int b = (int) Math.min(255, 12 + 18 * g1 + 58 * g2);
                small.setRGB(x, y, (r << 16) | (gr << 8) | b);
            }
        }
        BufferedImage canvas = new BufferedImage(W, H, BufferedImage.TYPE_INT_ARGB);
        Graphics2D g = newG(canvas);
        g.drawImage(small, 0, 0, W, H, null);
        g.dispose();
        return canvas;
    }

    // Ellipse (672,930)-(1892,1045) filled black alpha 150, Gaussian blur sigma 45.
    // Computed at 1/4 scale and upscaled bilinear.
    static void castShadow(BufferedImage canvas) {
        int sw = W / 4, sh = H / 4;
        double cx = (672 + 1892) / 2.0 / 4, cy = (930 + 1045) / 2.0 / 4;
        double rx = (1892 - 672) / 2.0 / 4, ry = (1045 - 930) / 2.0 / 4;
        float[][] a = new float[sh][sw];
        for (int y = 0; y < sh; y++) {
            for (int x = 0; x < sw; x++) {
                double dx = (x + 0.5 - cx) / rx, dy = (y + 0.5 - cy) / ry;
                if (dx * dx + dy * dy <= 1.0) a[y][x] = 150f / 255f;
            }
        }
        double sigma = 45.0 / 4.0;
        int rad = (int) Math.ceil(3 * sigma);
        float[] k = new float[2 * rad + 1];
        float sum = 0;
        for (int i = -rad; i <= rad; i++) {
            k[i + rad] = (float) Math.exp(-(i * i) / (2 * sigma * sigma));
            sum += k[i + rad];
        }
        for (int i = 0; i < k.length; i++) k[i] /= sum;
        float[][] tmp = new float[sh][sw];
        for (int y = 0; y < sh; y++) {
            for (int x = 0; x < sw; x++) {
                float s = 0;
                for (int i = -rad; i <= rad; i++) {
                    int xx = Math.min(sw - 1, Math.max(0, x + i));
                    s += a[y][xx] * k[i + rad];
                }
                tmp[y][x] = s;
            }
        }
        BufferedImage shadow = new BufferedImage(sw, sh, BufferedImage.TYPE_INT_ARGB);
        for (int y = 0; y < sh; y++) {
            for (int x = 0; x < sw; x++) {
                float s = 0;
                for (int i = -rad; i <= rad; i++) {
                    int yy = Math.min(sh - 1, Math.max(0, y + i));
                    s += tmp[yy][x] * k[i + rad];
                }
                int al = Math.min(255, Math.round(s * 255f));
                shadow.setRGB(x, y, al << 24);
            }
        }
        Graphics2D g = newG(canvas);
        g.drawImage(shadow, 0, 0, W, H, null);
        g.dispose();
    }

    static BufferedImage applyRoundedMask(BufferedImage src, double radius) {
        int w = src.getWidth(), h = src.getHeight(), ss = 4;
        BufferedImage mask = new BufferedImage(w * ss, h * ss, BufferedImage.TYPE_BYTE_GRAY);
        Graphics2D mg = newG(mask);
        mg.setColor(Color.WHITE);
        mg.fill(new RoundRectangle2D.Double(0, 0, w * ss, h * ss, radius * ss * 2, radius * ss * 2));
        mg.dispose();
        int[] px = src.getRGB(0, 0, w, h, null, 0, w);
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                int s = 0;
                for (int j = 0; j < ss; j++) {
                    for (int i = 0; i < ss; i++) {
                        s += mask.getRaster().getSample(x * ss + i, y * ss + j, 0);
                    }
                }
                int m = s / (ss * ss);
                int idx = y * w + x;
                int sa = px[idx] >>> 24;
                int a = sa * m / 255;
                px[idx] = (a << 24) | (px[idx] & 0xFFFFFF);
            }
        }
        BufferedImage out = new BufferedImage(w, h, BufferedImage.TYPE_INT_ARGB);
        out.setRGB(0, 0, w, h, px, 0, w);
        return out;
    }

    static BufferedImage roundedIcon(int size) throws Exception {
        BufferedImage bg = ImageIO.read(new File(PROJ + "/AppScope/resources/base/media/background.png"));
        BufferedImage fg = ImageIO.read(new File(PROJ + "/AppScope/resources/base/media/foreground.png"));
        BufferedImage comp = new BufferedImage(1024, 1024, BufferedImage.TYPE_INT_ARGB);
        Graphics2D g = newG(comp);
        g.drawImage(bg, 0, 0, 1024, 1024, null);
        g.drawImage(fg, 0, 0, 1024, 1024, null);
        g.dispose();
        Image scaled = comp.getScaledInstance(size, size, Image.SCALE_AREA_AVERAGING);
        BufferedImage icon = new BufferedImage(size, size, BufferedImage.TYPE_INT_ARGB);
        Graphics2D g2 = newG(icon);
        g2.drawImage(scaled, 0, 0, null);
        g2.dispose();
        return applyRoundedMask(icon, size * 0.225);
    }

    static BufferedImage screenFrom(File file) throws Exception {
        BufferedImage img = ImageIO.read(file);
        double sc = Math.min(SCREEN_W / (double) img.getWidth(), SCREEN_H / (double) img.getHeight());
        int tw = (int) Math.round(img.getWidth() * sc), th = (int) Math.round(img.getHeight() * sc);
        Image scaled = img.getScaledInstance(tw, th, Image.SCALE_AREA_AVERAGING);
        BufferedImage screen = new BufferedImage(SCREEN_W, SCREEN_H, BufferedImage.TYPE_INT_RGB);
        Graphics2D g = screen.createGraphics();
        g.setColor(Color.BLACK);
        g.fillRect(0, 0, SCREEN_W, SCREEN_H);
        g.drawImage(scaled, (SCREEN_W - tw) / 2, (SCREEN_H - th) / 2, null);
        g.dispose();
        return screen;
    }

    static BufferedImage laptopFrame(BufferedImage screen) {
        int sw = SCREEN_W, sh = SCREEN_H, bezel = 12;
        int fw = sw + bezel * 2, fh = sh + bezel * 2, frameH = fh + 34;
        BufferedImage masked = applyRoundedMask(screen, 10);
        BufferedImage frame = new BufferedImage(fw, frameH, BufferedImage.TYPE_INT_ARGB);
        Graphics2D g = newG(frame);
        fillRound(g, 0, 0, fw - 1, fh - 1, 20, new Color(20, 22, 25, 255), null, 0);
        fillRound(g, 1, 1, fw - 3, fh - 3, 19, null, new Color(48, 52, 58, 255), 2f);
        g.drawImage(masked, bezel, bezel, null);
        g.setColor(new Color(10, 12, 14, 255));
        g.fill(new Ellipse2D.Float(fw / 2f - 2.5f, bezel / 2f - 2.5f, 5f, 5f));
        int baseW = fw + 136;
        int baseX = (fw - baseW) / 2;
        fillRound(g, baseX, fh - 2, baseW + 1, 33, 12, new Color(42, 46, 50, 255), null, 0);
        g.setColor(new Color(64, 69, 74, 255));
        g.fill(new Rectangle2D.Float(baseX + 12, fh - 2, baseW - 24 + 1, 5));
        fillRound(g, fw / 2f - 110, fh + 1, 220, 10, 5, new Color(15, 17, 19, 255), null, 0);
        g.setColor(new Color(22, 24, 26, 255));
        g.setStroke(new BasicStroke(2f));
        g.draw(new Line2D.Float(baseX + 3, fh + 30, baseX + baseW - 3, fh + 30));
        g.dispose();
        return frame;
    }

    static void drawBrand(Graphics2D g, float left, float top) throws Exception {
        g.drawImage(roundedIcon(64), (int) left, (int) top, null);
        drawText(g, "AssaultCubeH", left + 64 + 18, top + 45, 40, HEAD, 40 * 0.032f);
    }

    static void drawBadge(Graphics2D g, float right, float top, String label) {
        float tw = textWidth(label, 20);
        float w = 34 + tw + 40;
        float x = right - w;
        fillRound(g, x, top, w, 40, 20, new Color(16, 11, 12), new Color(60, 40, 32), 1f);
        g.setColor(HEAD_ACCENT);
        g.fill(new Ellipse2D.Float(x + 18, top + 15, 10, 10));
        drawText(g, label, x + 36, top + 21, 20, new Color(206, 190, 174), 20 * 0.018f);
    }

    static void drawCopy(Graphics2D g, Spec spec) {
        float eyebrowY = 158, line1Y = 265, line2Y = 357;
        float descY = 408, chipsY = 482, checkY = 580, footerY = 1025;

        g.setColor(HEAD_ACCENT);
        g.setStroke(new BasicStroke(3f));
        g.draw(new Line2D.Float(110, eyebrowY - 10, 150, eyebrowY - 10));
        drawText(g, spec.eyebrow, 160, eyebrowY, 22, EYEBROW, 22 * 0.018f);

        drawText(g, spec.line1, 108, line1Y, 92, HEAD, 92 * 0.058f);
        drawText(g, spec.line2, 108, line2Y, 92, HEAD_ACCENT, 92 * 0.058f);

        float dy = descY;
        for (String line : spec.desc) {
            drawText(g, line, 110, dy, 30, DESC, 0);
            dy += 42;
        }

        float cx = 110;
        for (String chip : spec.chips) {
            float tw = textWidth(chip, 21);
            float w = 18 + 10 + 12 + tw + 18;
            fillRound(g, cx, chipsY, w, 44, 22, CHIP_BG, CHIP_LINE, 1f);
            g.setColor(HEAD_ACCENT);
            g.fill(new Ellipse2D.Float(cx + 18, chipsY + 17, 10, 10));
            drawText(g, chip, cx + 40, chipsY + 23, 21, CHIP_TEXT, 0);
            cx += w + 12;
        }

        for (int i = 0; i < spec.checks.length; i++) {
            float cy = checkY + i * 52 + 13;
            g.setColor(CHECK_RING);
            g.setStroke(new BasicStroke(2f));
            g.draw(new Ellipse2D.Float(123 - 13, cy - 13, 26, 26));
            float s = 26 * 0.62f;
            Path2D.Float tick = new Path2D.Float();
            tick.moveTo(123 - s * 0.42f, cy + s * 0.02f);
            tick.lineTo(123 - s * 0.1f, cy + s * 0.34f);
            tick.lineTo(123 + s * 0.46f, cy - s * 0.34f);
            g.setColor(HEAD_ACCENT);
            g.setStroke(new BasicStroke(2.2f, BasicStroke.CAP_ROUND, BasicStroke.JOIN_ROUND));
            g.draw(tick);
            drawText(g, spec.checks[i], 152, cy + 9, 26, CHECK_TEXT, 0);
        }

        drawText(g, spec.footer, 110, footerY, 24, NOTE, 0);
    }

    static BufferedImage compose(Spec spec) throws Exception {
        BufferedImage canvas = makeBackground();
        castShadow(canvas);
        BufferedImage screen = screenFrom(new File(SRC, spec.screen));
        BufferedImage frame = laptopFrame(screen);
        Graphics2D g = newG(canvas);
        g.drawImage(frame, FRAME_X, FRAME_Y, null);
        drawBrand(g, 110, 62);
        drawBadge(g, 1810, 74, "鸿蒙原生");
        drawCopy(g, spec);
        g.dispose();
        BufferedImage rgb = new BufferedImage(W, H, BufferedImage.TYPE_INT_RGB);
        Graphics2D g2 = rgb.createGraphics();
        g2.setColor(Color.BLACK);
        g2.fillRect(0, 0, W, H);
        g2.drawImage(canvas, 0, 0, null);
        g2.dispose();
        return rgb;
    }

    public static void main(String[] args) throws Exception {
        BASE = Font.createFont(Font.TRUETYPE_FONT, new File(FONT_PATH));
        new File(OUT).mkdirs();
        for (Spec spec : SPECS) {
            File src = new File(SRC, spec.screen);
            if (!src.exists()) throw new IllegalStateException("missing screenshot: " + src);
            BufferedImage image = compose(spec);
            File target = new File(OUT, spec.name + ".png");
            ImageIO.write(image, "png", target);
            System.out.println(target + " " + image.getWidth() + "x" + image.getHeight());
        }
    }
}
