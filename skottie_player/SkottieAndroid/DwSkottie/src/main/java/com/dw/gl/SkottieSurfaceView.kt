package com.dw.gl

import android.content.Context
import android.opengl.GLSurfaceView
import android.os.*
import android.util.AttributeSet
import android.view.SurfaceHolder
import android.view.TextureView
import com.dw.skottie.SkottieRunner
import java.io.InputStream

class SkottieSurfaceView(context: Context?, attrs: AttributeSet?) :
    GLSurfaceView(context, attrs){
    override fun surfaceCreated(holder: SurfaceHolder) {
        super.surfaceCreated(holder)
        val anim = SkottieRunner.getInstance()
            .createAnimation(
                this,
                null,
                android.R.color.background_dark,
                -1
            )
    }
}