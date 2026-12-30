package com.terracore.reactor;

import android.content.Context;
import android.net.Uri;
import android.os.Looper;
import android.util.Log;
import org.json.JSONObject;
import java.io.*;
import java.net.HttpURLConnection;
import java.net.URL;
import java.security.MessageDigest;
import java.util.*;

final class LocalAssetSource {
    private static final String TAG = "ReactorLocalAssets";
    private static final String BASE = "http://127.0.0.1:8080";
    // Runtime GLB/glTF model reads and verified downloads are enabled.
    static final boolean ENABLE_MODEL_ASSET_LOADING = true;
    private static final int CONNECT_MS = 1500, READ_MS = 15000, MANIFEST_LIMIT = 8 * 1024 * 1024;
    private static volatile Map<String, Entry> manifest;
    interface ProgressListener { void onProgress(String path,long received,long total); }
    private static volatile ProgressListener progressListener;
    static void setProgressListener(ProgressListener listener) { progressListener=listener; }

    private static final class Entry {
        final long size; final String hash;
        Entry(long size, String hash) { this.size=size; this.hash=hash; }
    }
    private LocalAssetSource() {}

    static int checkServer() throws Exception { return getManifest().size(); }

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

        Entry entry = getManifest().get(path);
        if (entry == null) throw new IOException("本地资源清单缺少文件：" + path
                + "；请检查 Termux 资源目录并重新生成 manifest");
        if (entry.size <= 0 || entry.size > limit)
            throw new IOException("本地资源大小超出限制：" + path + " (" + entry.size + " bytes)");

        File root = new File(context.getFilesDir(), "local-resource-cache");
        File target = new File(root, path);
        File parent = target.getParentFile();
        if (parent == null || (!parent.isDirectory() && !parent.mkdirs()))
            throw new IOException("无法创建资源缓存目录：" + path);
        if (valid(target, entry)) return readFile(target, limit);

        File part = new File(parent, target.getName() + ".part");
        Exception failure = null;
        for (int attempt=1; attempt<=2; attempt++) {
            if (part.exists() && !part.delete()) throw new IOException("无法清理不完整缓存：" + path);
            try {
                download(path, entry, part, limit);
                if (target.exists() && !target.delete()) throw new IOException("无法替换缓存：" + path);
                if (!part.renameTo(target)) throw new IOException("无法提交缓存文件：" + path);
                Log.i(TAG, "SHA-256 verified and cached " + path + " (" + entry.size + " bytes)");
                return readFile(target, limit);
            } catch (Exception e) {
                failure=e; if (part.exists()) part.delete();
                Log.w(TAG, "Download attempt " + attempt + " failed for " + path, e);
            }
        }
        throw new IOException("本地资源下载失败：" + path + "；请确认 Termux 服务运行于 " + BASE, failure);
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

    private static Map<String,Entry> getManifest() throws Exception {
        if (manifest != null) return manifest;
        synchronized (LocalAssetSource.class) {
            if (manifest != null) return manifest;
            JSONObject root=new JSONObject(new String(request(MANIFEST_LIMIT, BASE+"/manifest.json"), java.nio.charset.StandardCharsets.UTF_8));
            if(root.optInt("version",-1)!=1) throw new IOException("Unsupported local asset manifest version");
            JSONObject files=root.getJSONObject("files"); Map<String,Entry> parsed=new HashMap<>();
            Iterator<String> it=files.keys();
            while(it.hasNext()) {
                String path=it.next();
                if(!isSafeRelativePath(path)||!isExternalAssetPath(path)) continue;
                JSONObject item=files.getJSONObject(path); long size=item.getLong("size");
                String hash=item.getString("sha256").toLowerCase(Locale.ROOT);
                if(size<=0||!hash.matches("[0-9a-f]{64}")) throw new IOException("Invalid manifest entry: "+path);
                parsed.put(path,new Entry(size,hash));
            }
            if(parsed.isEmpty()) throw new IOException("Manifest has no external runtime resources");
            manifest=Collections.unmodifiableMap(parsed);
            Log.i(TAG,"Loaded manifest with "+parsed.size()+" external resources"); return manifest;
        }
    }

    private static boolean valid(File file, Entry entry) {
        if(!file.isFile()||file.length()!=entry.size) return false;
        try(InputStream in=new BufferedInputStream(new FileInputStream(file))) {
            MessageDigest md=MessageDigest.getInstance("SHA-256"); byte[] buf=new byte[32768]; int n; long total=0;
            while((n=in.read(buf))!=-1) { total+=n; if(total>entry.size)return false; md.update(buf,0,n); }
            return entry.hash.equals(hex(md.digest()));
        } catch(Exception ignored) { return false; }
    }

    private static void download(String path, Entry entry, File part, int limit) throws Exception {
        HttpURLConnection c=null;
        try {
            c=(HttpURLConnection)new URL(BASE+"/"+Uri.encode(path,"/")).openConnection();
            c.setRequestMethod("GET"); c.setConnectTimeout(CONNECT_MS); c.setReadTimeout(READ_MS);
            c.setInstanceFollowRedirects(false); c.setRequestProperty("Accept-Encoding","identity");
            int status=c.getResponseCode();
            if(status!=200) throw new IOException("HTTP "+status+" downloading "+path);
            long length=c.getContentLengthLong();
            if(length>=0&&length!=entry.size) throw new IOException("Content-Length mismatch for "+path);
            MessageDigest md=MessageDigest.getInstance("SHA-256"); long total=0;
            try(InputStream in=new BufferedInputStream(c.getInputStream());
                FileOutputStream fos=new FileOutputStream(part); BufferedOutputStream out=new BufferedOutputStream(fos)) {
                byte[] buf=new byte[32768]; int n;
                while((n=in.read(buf))!=-1) {
                    total+=n; if(total>limit||total>entry.size) throw new IOException("Response exceeded declared size: "+path);
                    md.update(buf,0,n); out.write(buf,0,n);
                    ProgressListener listener=progressListener;
                    if(listener!=null) listener.onProgress(path,total,entry.size);
                }
                out.flush(); fos.getFD().sync();
            }
            String actual=hex(md.digest());
            if(total!=entry.size||!entry.hash.equals(actual))
                throw new IOException("SHA-256/size mismatch for "+path+": received "+total+" bytes");
        } finally { if(c!=null)c.disconnect(); }
    }

    private static byte[] request(int limit, String url) throws Exception {
        HttpURLConnection c=null;
        try {
            c=(HttpURLConnection)new URL(url).openConnection(); c.setConnectTimeout(CONNECT_MS);
            c.setReadTimeout(READ_MS); c.setRequestProperty("Accept-Encoding","identity");
            int status=c.getResponseCode(); if(status!=200) throw new IOException("HTTP "+status+" from "+url);
            try(InputStream in=c.getInputStream(); ByteArrayOutputStream out=new ByteArrayOutputStream()) {
                byte[] buf=new byte[8192]; int n; long total=0;
                while((n=in.read(buf))!=-1) { total+=n; if(total>limit)throw new IOException("Manifest exceeds size limit"); out.write(buf,0,n); }
                return out.toByteArray();
            }
        } finally { if(c!=null)c.disconnect(); }
    }

    private static byte[] readFile(File file,int limit) throws Exception {
        try(InputStream in=new BufferedInputStream(new FileInputStream(file)); ByteArrayOutputStream out=new ByteArrayOutputStream()) {
            byte[] buf=new byte[32768]; int n; long total=0;
            while((n=in.read(buf))!=-1) { total+=n; if(total>limit)throw new IOException("Cached resource exceeds limit"); out.write(buf,0,n); }
            return out.toByteArray();
        }
    }
    private static String hex(byte[] bytes) {
        StringBuilder s=new StringBuilder(bytes.length*2);
        for(byte b:bytes)s.append(String.format(Locale.ROOT,"%02x",b&255));
        return s.toString();
    }
}
