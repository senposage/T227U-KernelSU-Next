import android.graphics.Bitmap;
import android.graphics.BitmapShader;
import android.graphics.Color;
import android.graphics.HardwareRenderer;
import android.graphics.Matrix;
import android.graphics.Paint;
import android.graphics.PixelFormat;
import android.graphics.RecordingCanvas;
import android.graphics.RenderNode;
import android.graphics.RuntimeShader;
import android.graphics.Shader;
import android.media.Image;
import android.media.ImageReader;
import android.os.Looper;
import java.nio.ByteBuffer;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Paths;

public final class Gsr1Probe {
    private static final int W = 80;
    private static final int H = 60;

    private static BitmapShader input(Bitmap source, int filter) {
        BitmapShader shader = new BitmapShader(source, Shader.TileMode.CLAMP, Shader.TileMode.CLAMP);
        shader.setFilterMode(filter);
        return shader;
    }

    private static int[] draw(ImageReader reader, HardwareRenderer renderer,
                              RenderNode node, Shader shader) throws InterruptedException {
        Paint paint = new Paint();
        paint.setShader(shader);
        RecordingCanvas canvas = node.beginRecording();
        canvas.drawColor(Color.MAGENTA);
        canvas.drawRect(0, 0, W, H, paint);
        node.endRecording();
        renderer.createRenderRequest().setWaitForPresent(true).syncAndDraw();
        Image result = null;
        for (int i = 0; result == null && i < 20; ++i) {
            result = reader.acquireLatestImage();
            if (result == null) Thread.sleep(10);
        }
        if (result == null) throw new AssertionError("No rendered frame");
        try (Image image = result) {
            Image.Plane plane = image.getPlanes()[0];
            ByteBuffer pixels = plane.getBuffer();
            int[] rgba = new int[W * H];
            for (int y = 0; y < H; ++y) {
                for (int x = 0; x < W; ++x) {
                    int offset = y * plane.getRowStride() + x * plane.getPixelStride();
                    int color = (pixels.get(offset) & 255) << 24
                             | (pixels.get(offset + 1) & 255) << 16
                             | (pixels.get(offset + 2) & 255) << 8
                             | (pixels.get(offset + 3) & 255);
                    rgba[y * W + x] = color;
                }
            }
            return rgba;
        }
    }

    public static void main(String[] args) throws Exception {
        Looper.prepareMainLooper();
        String sksl = new String(Files.readAllBytes(Paths.get(args[0])), StandardCharsets.UTF_8);
        try (ImageReader reader = ImageReader.newInstance(W, H, PixelFormat.RGBA_8888, 3)) {
            HardwareRenderer renderer = new HardwareRenderer();
            RenderNode node = new RenderNode("Gsr1Probe");
            node.setPosition(0, 0, W, H);
            renderer.setSurface(reader.getSurface());
            renderer.setContentRoot(node);
            try {
                for (boolean flat : new boolean[]{true, false}) {
                    Bitmap source = Bitmap.createBitmap(64, 48, Bitmap.Config.ARGB_8888);
                    for (int y = 0; y < source.getHeight(); ++y) {
                        for (int x = 0; x < source.getWidth(); ++x) {
                            int value = flat ? 128 : 48 + Math.floorMod(x * 19 + y * 13 + (x ^ y) * 7, 160);
                            source.setPixel(x, y, Color.rgb(value, value, value));
                        }
                    }
                    Matrix scale = new Matrix();
                    scale.setScale(1.25f, 1.25f);
                    BitmapShader baseline = input(source, BitmapShader.FILTER_MODE_LINEAR);
                    baseline.setLocalMatrix(scale);
                    RuntimeShader effect = new RuntimeShader(sksl);
                    effect.setInputShader("uLinear", input(source, BitmapShader.FILTER_MODE_LINEAR));
                    effect.setInputShader("uPoint", input(source, BitmapShader.FILTER_MODE_NEAREST));
                    effect.setLocalMatrix(scale);
                    int[] a = draw(reader, renderer, node, baseline);
                    int[] b = draw(reader, renderer, node, effect);
                    int changed = 0, peak = 0;
                    for (int i = 0; i < b.length; ++i) {
                        if ((b[i] & 255) != 255) throw new AssertionError("Alpha changed");
                        if (a[i] != b[i]) ++changed;
                        peak = Math.max(peak, Math.abs((a[i] >>> 24) - (b[i] >>> 24)));
                    }
                    System.out.printf("flat=%s pixels=%d changed=%d maxDelta=%d center=%08x%n",
                                      flat, b.length, changed, peak, b[H / 2 * W + W / 2]);
                    if (flat && (peak > 1 || b[H / 2 * W + W / 2] != 0x808080ff)) {
                        throw new AssertionError("Flat-field drift");
                    }
                    if (!flat && (changed == 0 || peak > 25)) {
                        throw new AssertionError("Expected bounded nonzero edge correction");
                    }
                }
                System.out.println("PASS: PowerVR draw, flat field, edge correction, alpha");
            } finally {
                renderer.destroy();
            }
        }
    }
}
