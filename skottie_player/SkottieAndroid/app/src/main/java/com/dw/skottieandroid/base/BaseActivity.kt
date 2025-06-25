package com.dw.skottieandroid.base

import android.Manifest
import android.content.Context
import android.content.pm.PackageManager
import android.os.Build
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import androidx.annotation.AnimRes
import androidx.annotation.AnimatorRes
import androidx.appcompat.app.AppCompatActivity
import androidx.fragment.app.Fragment
import androidx.fragment.app.FragmentManager
import androidx.fragment.app.commit
import androidx.viewbinding.ViewBinding

abstract class BaseActivity<VB : ViewBinding> : AppCompatActivity() {

    protected lateinit var binding: VB
    protected val handler by lazy {
        Handler(Looper.getMainLooper())
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        binding = initBinding()
        setContentView(binding.root)

        initView()
    }

    abstract fun initBinding(): VB

    abstract fun initView()

    fun popBackStack() {
        supportFragmentManager.popBackStack()
    }

    open fun isShowingFragment(
        fragmentManager: FragmentManager,
        vararg modelClasses: Class<*>
    ): Boolean {
        try {
            modelClasses.forEach { clazz ->
                if (fragmentManager.fragments.any { it.isAdded && clazz.isInstance(it) }) {
                    return true
                }
            }
        } catch (e: Exception) {
            e.printStackTrace()
        }
        return false
    }

    open fun addFragment(
        fragment: Fragment, idContainer: Int, addBackStack: Boolean = true,
        @AnimatorRes @AnimRes enter: Int = enterAnim(),
        @AnimatorRes @AnimRes exit: Int = exitAnim(),
        @AnimatorRes @AnimRes popEnter: Int = popEnterAnim(),
        @AnimatorRes @AnimRes popExit: Int = popExitAnim(),
        tag: String? = null,
        allowStateLoss: Boolean = false
    ) {
        supportFragmentManager.commit(allowStateLoss) {
            setCustomAnimations(enter, exit, popEnter, popExit)
            if (addBackStack) {
                addToBackStack(tag ?: fragment::class.java.simpleName)
            }
            add(idContainer, fragment)
        }
    }

    open fun replaceFragment(
        fragment: Fragment, idContainer: Int, addBackStack: Boolean = true,
        @AnimatorRes @AnimRes enter: Int = enterAnim(),
        @AnimatorRes @AnimRes exit: Int = exitAnim(),
        @AnimatorRes @AnimRes popEnter: Int = popEnterAnim(),
        @AnimatorRes @AnimRes popExit: Int = popExitAnim(),
        tag: String? = null,
        allowStateLoss: Boolean = false
    ) {
        supportFragmentManager.commit(allowStateLoss) {
            setCustomAnimations(enter, exit, popEnter, popExit)
            if (addBackStack) {
                addToBackStack(tag ?: fragment::class.java.simpleName)
            }
            replace(idContainer, fragment)
        }
    }

    private fun enterAnim() = 0
    private fun exitAnim() = 0
    private fun popEnterAnim() = 0
    private fun popExitAnim() = 0

    companion object {
        fun checkReadWritePermission(context: Context): Boolean {
            val permission: Array<String> =
                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
                    arrayOf(
                        Manifest.permission.READ_MEDIA_IMAGES,
                        Manifest.permission.READ_MEDIA_AUDIO,
                    )
                } else if (Build.VERSION.SDK_INT > Build.VERSION_CODES.Q) {
                    arrayOf(Manifest.permission.READ_EXTERNAL_STORAGE)
                } else {
                    arrayOf(
                        Manifest.permission.READ_EXTERNAL_STORAGE,
                        Manifest.permission.WRITE_EXTERNAL_STORAGE
                    )
                }
            return checkPermission(context, *permission)
        }

        fun checkPermission(context: Context, vararg permissions: String): Boolean {
            for (permission in permissions) {
                if (context.checkCallingOrSelfPermission(permission) != PackageManager.PERMISSION_GRANTED) {
                    return false
                }
            }
            return true
        }
    }

//    fun showInterstitialAd(showFrom: String, cb: AdListener? = null) {
//        UniversalAdFactory.showInterstitialAd(this, showFrom, cb)
//    }
}