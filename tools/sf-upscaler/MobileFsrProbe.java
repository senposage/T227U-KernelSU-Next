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

public final class MobileFsrProbe {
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
            RenderNode node = new RenderNode("MobileFsrProbe");
            node.setPosition(0, 0, W, H);
            renderer.setSurface(reader.getSurface());
            renderer.setContentRoot(node);
            try {
                java.util.Set<Long> texturedCrcs = new java.util.HashSet<>();
                for (int taps : new int[]{12, 4, 0}) {
                    for (int flat : new int[]{0, 128, 255, -1}) {
                        Bitmap source = Bitmap.createBitmap(64, 48, Bitmap.Config.ARGB_8888);
                        for (int y = 0; y < source.getHeight(); ++y) {
                            for (int x = 0; x < source.getWidth(); ++x) {
                                int red = flat >= 0 ? flat : 48 + (x * 19 + y * 13 + (x ^ y) * 7) % 160;
                                int green = flat >= 0 ? flat : 30 + (x * x + 4 * y) % 200;
                                int blue = flat >= 0 ? flat : 15 + (8 * x + 13 * y) % 220;
                                source.setPixel(x, y, Color.rgb(red, green, blue));
                            }
                        }
                        Matrix scale = new Matrix();
                        scale.setScale(1.25f, 1.25f);
                        BitmapShader baseline = input(source, BitmapShader.FILTER_MODE_LINEAR);
                        baseline.setLocalMatrix(scale);

                        RuntimeShader effect = new RuntimeShader("const int kTapCount = " + taps + ";\n" + sksl);
                        effect.setInputShader("uLinear", input(source, BitmapShader.FILTER_MODE_LINEAR));
                        effect.setInputShader("uPoint", input(source, BitmapShader.FILTER_MODE_NEAREST));
                        effect.setFloatUniform("uScale", 0.8f);
                        effect.setLocalMatrix(scale);

                        int[] bilinear = draw(reader, renderer, node, baseline);
                        int[] rendered = draw(reader, renderer, node, effect);
                        java.util.zip.CRC32 crc = new java.util.zip.CRC32();
                        int changed = 0;
                        for (int i = 0; i < rendered.length; ++i) {
                            int pixel = rendered[i];
                            if ((pixel & 255) != 255) throw new AssertionError("Alpha changed");
                            if (pixel != bilinear[i]) ++changed;
                            crc.update(pixel >>> 24);
                            crc.update(pixel >>> 16);
                            crc.update(pixel >>> 8);
                            crc.update(pixel);
                        }
                        if (flat >= 0 && changed != 0) throw new AssertionError("Drift on a flat field");
                        if (flat < 0 && (changed == 0 || !texturedCrcs.add(crc.getValue()))) {
                            throw new AssertionError("Expected distinct textured output for mode " + taps);
                        }
                        System.out.printf("taps=%d flat=%d changed=%d crc=%08x%n", taps, flat, changed, crc.getValue());
                    }
                }
                System.out.println("PASS: all three PowerVR filter effects and reference bilinear");
            } finally {
                renderer.destroy();
            }
        }
    }
}
