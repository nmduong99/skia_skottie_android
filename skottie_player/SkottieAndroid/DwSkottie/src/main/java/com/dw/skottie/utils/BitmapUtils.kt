package com.dw.skottie.utils

import android.graphics.Bitmap
import android.opengl.GLES20
import android.os.Build
import java.nio.IntBuffer

object BitmapUtils {

    @JvmStatic
    fun openglContextConvertToBitmap(mOutputWidth: Int, mOutputHeight: Int): Bitmap? {
        var mBitmap: Bitmap?
        val sdkString = Build.VERSION.RELEASE
        val ib = IntBuffer.wrap(IntArray((mOutputWidth * mOutputHeight)))
        ib.position(0)
        try {
            if (sdkString == "2.3.6") {
                GLES20.glPixelStorei(3333, 4)
            }
            GLES20.glReadPixels(
                0, 0,
                mOutputWidth,
                mOutputHeight, 6408, 5121, ib
            )
        } catch (e: java.lang.Exception) {
            print(e.message)
            mBitmap = null
        } catch (e2: Throwable) {
            print(e2.message)
            mBitmap = null
        }
        try {
            mBitmap = Bitmap.createBitmap(
                mOutputWidth,
                mOutputHeight, Bitmap.Config.ARGB_8888
            )
            mBitmap.copyPixelsFromBuffer(ib)
        } catch (th: Throwable) {
            mBitmap = null
        }
        ib.clear()
        return mBitmap
    }

}