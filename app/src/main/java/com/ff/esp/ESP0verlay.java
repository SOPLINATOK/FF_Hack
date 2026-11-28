package com.ff.esp;

import android.app.Service;
import android.content.Intent;
import android.graphics.PixelFormat;
import android.opengl.GLSurfaceView;
import android.os.IBinder;
import android.view.WindowManager;

public class ESPOverlay extends Service {
    private GLSurfaceView glView;
    static { System.loadLibrary("native-lib"); }

    public native void nativeInit(int width, int height);
    public native void nativeRender();

    @Override
    public IBinder onBind(Intent intent) { return null; }

    @Override
    public void onCreate() {
        super.onCreate();
        glView = new GLSurfaceView(this);
        glView.setEGLContextClientVersion(2);
        glView.setZOrderOnTop(true);
        glView.getHolder().setFormat(PixelFormat.TRANSPARENT);

        glView.setRenderer(new GLSurfaceView.Renderer() {
            @Override
            public void onSurfaceCreated(javax.microedition.khronos.opengles.GL10 gl, javax.microedition.khronos.egl.EGLConfig config) {}
            @Override
            public void onSurfaceChanged(javax.microedition.khronos.opengles.GL10 gl, int width, int height) { nativeInit(width, height); }
            @Override
            public void onDrawFrame(javax.microedition.khronos.opengles.GL10 gl) { nativeRender(); }
        });

        WindowManager wm = (WindowManager) getSystemService(WINDOW_SERVICE);
        WindowManager.LayoutParams params = new WindowManager.LayoutParams(
            WindowManager.LayoutParams.MATCH_PARENT, WindowManager.LayoutParams.MATCH_PARENT,
            WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY,
            WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE | WindowManager.LayoutParams.FLAG_NOT_TOUCHABLE,
            PixelFormat.TRANSLUCENT
        );
        wm.addView(glView, params);
    }
}
