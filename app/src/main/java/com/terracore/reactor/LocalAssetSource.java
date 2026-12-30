package com.terracore.reactor;

import android.content.Context;
import android.net.Uri;
import android.os.Looper;
import android.util.Log;
import java.io.*;
import java.net.HttpURLConnection;
import java.net.URL;
import java.security.MessageDigest;
import java.util.Locale;

final class LocalAssetSource {
    private static final String TAG = "ReactorLocalAssets";
    private static final String BASE = "http://127.0.0.1:8080";
    static final boolean ENABLE_MODEL_ASSET_LOADING = true;
    private static final int CONNECT_MS = 1500, READ_MS = 30000;
    interface ProgressListener { void onProgress(String path, long received, long total); }
    private static volatile ProgressListener progressListener;
    static void setProgressListener(ProgressListener listener) { progressListener = listener; }
    private LocalAssetSource() {}

    // A HEAD request to the server root is sufficient; no manifest or directory scan is required.
    static int checkServer() throws Exception {
        HttpURLConnection connection = null;
        try {
            connection = (HttpURLConnection) new URL(BASE + "/").openConnection();
            connection.setRequestMethod("HEAD");
            connection.setConnectTimeout(CONNECT_MS);
            connection.setReadTimeout(READ_MS);
            int status = connection.getResponseCode();
            if (status != HttpURLConnection.HTTP_OK)
                throw new IOException("HTTP " + status + " from " + BASE + "/");
            return 1;
        } finally {
            if (connection != null) connection.disconnect();
        }
    }

    static boolean isExternalAssetPath(String path) {
        if (path == null) return false;
        String lower = path.toLowerCase(Locale.ROOT);
        boolean imageFile = lower.endsWith(".png") || lower.endsWith(".jpg")
                || lower.endsWith(".jpeg") || lower.endsWith(".webp")
                || lower.endsWith(".tif") || lower.endsWith(".tiff");
        if (path.startsWith("models/")) {
            return imageFile || lower.endsWith(".glb") || lower.endsWith(".gltf")
                    || lower.endsWith(".bin");
        }
        return (path.startsWith("environment/") || path.startsWith("textures/")) && imageFile;
    }

    static boolean isModelAssetPath(String path) {
        if (path == null) return false;
        String lower = path.toLowerCase(Locale.ROOT);
        return path.startsWith("models/") || lower.endsWith(".glb")
                || lower.endsWith(".gltf") || lower.endsWith(".vrm")
                || lower.endsWith(".vrma");
    }

    static boolean isModelAssetReadAllowed(String path) {
        return ENABLE_MODEL_ASSET_LOADING || !isModelAssetPath(path);
    }

    static boolean isSafeRelativePath(String path) {
        if (path == null || path.isEmpty() || path.startsWith("/") || path.indexOf('\\') >= 0) return false;
        for (String part : path.split("/", -1))
            if (part.isEmpty() || ".".equals(part) || "..".equals(part)) return false;
        return true;
    }

    static byte[] read(Context context, String path, int limit) throws Exception {
        if (!isSafeRelativePath(path)) throw new SecurityException("Unsafe asset path: " + path);
        if (!isModelAssetReadAllowed(path))
            throw new IOException("Runtime model loading and downloads are disabled: " + path);
        if (!isExternalAssetPath(path)) return readPackagedAsset(context, path, limit);
        if (Looper.myLooper() == Looper.getMainLooper())
            throw new IllegalStateException("Local asset network access must not run on the UI thread");

        File root = new File(context.getFilesDir(), "local-resource-cache");
        File target = new File(root, path);
        File parent = target.getParentFile();
        if (parent == null || (!parent.isDirectory() && !parent.mkdirs()))
            throw new IOException("无法创建资源缓存目录：" + path);
        File hashFile = new File(parent, target.getName() + ".sha256");
        if (valid(target, hashFile, limit)) return readFile(target, limit);

        File part = new File(parent, target.getName() + ".part");
        File hashPart = new File(parent, target.getName() + ".sha256.part");
        Exception failure = null;
        for (int attempt = 1; attempt <= 2; attempt++) {
            if (part.exists() && !part.delete()) throw new IOException("无法清理不完整缓存：" + path);
            if (hashPart.exists() && !hashPart.delete()) throw new IOException("无法清理缓存校验文件：" + path);
            try {
                DownloadResult result = download(path, part, limit);
                writeText(hashPart, result.sha256 + "\n");
                if (target.exists() && !target.delete()) throw new IOException("无法替换缓存：" + path);
                if (hashFile.exists() && !hashFile.delete()) throw new IOException("无法替换缓存校验文件：" + path);
                if (!part.renameTo(target)) throw new IOException("无法提交缓存文件：" + path);
                if (!hashPart.renameTo(hashFile)) {
                    target.delete();
                    throw new IOException("无法提交缓存校验文件：" + path);
                }
                Log.i(TAG, "Downloaded and locally SHA-256 fingerprinted " + path
                        + " (" + result.size + " bytes)");
                return readFile(target, limit);
            } catch (Exception error) {
                failure = error;
                if (part.exists()) part.delete();
                if (hashPart.exists()) hashPart.delete();
                Log.w(TAG, "Download attempt " + attempt + " failed for " + path, error);
            }
        }
        throw new IOException("本地资源下载失败：" + path + "；请确认 Termux 直接资源服务器运行于 " + BASE, failure);
    }

    private static byte[] readPackagedAsset(Context context, String path, int limit) throws Exception {
        try (InputStream in = new BufferedInputStream(context.getAssets().open(path));
             ByteArrayOutputStream out = new ByteArrayOutputStream()) {
            byte[] buffer = new byte[32768];
            int count;
            long total = 0;
            while ((count = in.read(buffer)) != -1) {
                total += count;
                if (total > limit) throw new IOException("Packaged runtime asset exceeds limit: " + path);
                out.write(buffer, 0, count);
            }
            if (total <= 0) throw new IOException("Packaged runtime asset is empty: " + path);
            return out.toByteArray();
        }
    }

    private static final class DownloadResult {
        final long size;
        final String sha256;
        DownloadResult(long size, String sha256) { this.size = size; this.sha256 = sha256; }
    }

    private static DownloadResult download(String path, File part, int limit) throws Exception {
        HttpURLConnection connection = null;
        try {
            String url = BASE + "/" + Uri.encode(path, "/");
            connection = (HttpURLConnection) new URL(url).openConnection();
            connection.setRequestMethod("GET");
            connection.setConnectTimeout(CONNECT_MS);
            connection.setReadTimeout(READ_MS);
            connection.setInstanceFollowRedirects(false);
            connection.setRequestProperty("Accept-Encoding", "identity");
            int status = connection.getResponseCode();
            if (status != HttpURLConnection.HTTP_OK)
                throw new IOException("HTTP " + status + " downloading " + path + " from " + url);
            long declaredLength = connection.getContentLengthLong();
            if (declaredLength == 0 || declaredLength > limit)
                throw new IOException("Invalid or oversized Content-Length for " + path + ": " + declaredLength);

            MessageDigest digest = MessageDigest.getInstance("SHA-256");
            long total = 0;
            try (InputStream in = new BufferedInputStream(connection.getInputStream());
                 FileOutputStream file = new FileOutputStream(part);
                 BufferedOutputStream out = new BufferedOutputStream(file)) {
                byte[] buffer = new byte[32768];
                int count;
                while ((count = in.read(buffer)) != -1) {
                    total += count;
                    if (total > limit || (declaredLength >= 0 && total > declaredLength))
                        throw new IOException("Response exceeded allowed size for " + path);
                    digest.update(buffer, 0, count);
                    out.write(buffer, 0, count);
                    ProgressListener listener = progressListener;
                    if (listener != null) listener.onProgress(path, total, declaredLength);
                }
                out.flush();
                file.getFD().sync();
            }
            if (total <= 0 || (declaredLength >= 0 && total != declaredLength))
                throw new IOException("Incomplete response for " + path + ": received " + total
                        + " of " + declaredLength + " bytes");
            return new DownloadResult(total, hex(digest.digest()));
        } finally {
            if (connection != null) connection.disconnect();
        }
    }

    // This fingerprint protects the app's cache against later corruption; it is not a
    // trusted remote checksum. The direct static-file protocol has no server-side hash.
    private static boolean valid(File file, File hashFile, int limit) {
        if (!file.isFile() || file.length() <= 0 || file.length() > limit || !hashFile.isFile())
            return false;
        try (InputStream in = new BufferedInputStream(new FileInputStream(file))) {
            String expected = readText(hashFile).trim().toLowerCase(Locale.ROOT);
            if (!expected.matches("[0-9a-f]{64}")) return false;
            MessageDigest digest = MessageDigest.getInstance("SHA-256");
            byte[] buffer = new byte[32768];
            int count;
            long total = 0;
            while ((count = in.read(buffer)) != -1) {
                total += count;
                if (total > limit) return false;
                digest.update(buffer, 0, count);
            }
            return expected.equals(hex(digest.digest()));
        } catch (Exception ignored) {
            return false;
        }
    }

    private static void writeText(File file, String value) throws IOException {
        try (FileOutputStream out = new FileOutputStream(file)) {
            out.write(value.getBytes(java.nio.charset.StandardCharsets.US_ASCII));
            out.getFD().sync();
        }
    }

    private static String readText(File file) throws IOException {
        try (InputStream in = new FileInputStream(file);
             ByteArrayOutputStream out = new ByteArrayOutputStream()) {
            byte[] buffer = new byte[256];
            int count;
            while ((count = in.read(buffer)) != -1) out.write(buffer, 0, count);
            return new String(out.toByteArray(), java.nio.charset.StandardCharsets.US_ASCII);
        }
    }

    private static byte[] readFile(File file, int limit) throws Exception {
        try (InputStream in = new BufferedInputStream(new FileInputStream(file));
             ByteArrayOutputStream out = new ByteArrayOutputStream()) {
            byte[] buffer = new byte[32768];
            int count;
            long total = 0;
            while ((count = in.read(buffer)) != -1) {
                total += count;
                if (total > limit) throw new IOException("Cached resource exceeds limit");
                out.write(buffer, 0, count);
            }
            return out.toByteArray();
        }
    }

    private static String hex(byte[] bytes) {
        StringBuilder result = new StringBuilder(bytes.length * 2);
        for (byte value : bytes) result.append(String.format(Locale.ROOT, "%02x", value & 255));
        return result.toString();
    }
}
