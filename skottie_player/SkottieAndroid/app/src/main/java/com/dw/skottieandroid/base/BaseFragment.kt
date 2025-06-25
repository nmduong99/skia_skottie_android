package com.dw.skottieandroid.base

import android.content.BroadcastReceiver
import android.content.IntentFilter
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.view.LayoutInflater
import android.view.View
import android.view.ViewGroup
import android.view.inputmethod.InputMethodManager
import androidx.core.content.ContextCompat
import androidx.fragment.app.Fragment
import androidx.fragment.app.FragmentManager
import androidx.localbroadcastmanager.content.LocalBroadcastManager
import androidx.viewbinding.ViewBinding
import java.util.concurrent.atomic.AtomicReference

abstract class BaseFragment<VB : ViewBinding> : Fragment() {
    protected lateinit var binding: VB
    protected val handler by lazy {
        Handler(Looper.getMainLooper())
    }
    protected val baseActivity by lazy {
        (activity as? BaseActivity<*>)
    }

    enum class FragmentState {
        CREATED,
        STARTED,
        STOPPED
    }

    private val fragState = AtomicReference<FragmentState>(FragmentState.CREATED)
    override fun onStart() {
        super.onStart()
        fragState.set(FragmentState.STARTED)
    }

    override fun onStop() {
        fragState.set(FragmentState.STOPPED)
        super.onStop()
    }

    fun isState(state: FragmentState) = fragState.get() === state

    override fun onCreateView(
        inflater: LayoutInflater, container: ViewGroup?, savedInstanceState: Bundle?
    ): View {
        binding = initBinding(inflater, container)
        return binding.root
    }

    override fun onViewCreated(view: View, savedInstanceState: Bundle?) {
        super.onViewCreated(view, savedInstanceState)
        initView()
        onFirebaseLogEvent()
    }

    abstract fun initBinding(inflater: LayoutInflater, container: ViewGroup?): VB
    abstract fun initView()
    open fun onFirebaseLogEvent() {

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

    fun getFragment(fragmentManager: FragmentManager, clazz: Class<*>): Fragment? {
        return fragmentManager.fragments.firstOrNull { clazz.isInstance(it) }
    }


    open fun onBackPressed() {
        baseActivity?.popBackStack()
    }


    fun hideKeyboard(view: View) {
        context?.let {
            if (view.isFocused) {
                view.clearFocus()
            }
            ContextCompat.getSystemService(it, InputMethodManager::class.java)
                ?.hideSoftInputFromWindow(view.windowToken, 0)
        }
    }

    fun showKeyboard(view: View) {
        context?.let {
            if (!view.isFocused) {
                view.requestFocus()
            }
            ContextCompat.getSystemService(it, InputMethodManager::class.java)
                ?.showSoftInput(view, InputMethodManager.SHOW_IMPLICIT)
        }
    }


    fun register(receiver: BroadcastReceiver, vararg actionNames: String?) {
        try {
            activity?.let {
                for (action in actionNames) {
                    LocalBroadcastManager.getInstance(it)
                        .registerReceiver(receiver, IntentFilter(action))
                }
            }
        } catch (e: java.lang.Exception) {
            e.printStackTrace()
        }
    }

    fun unregister(receiver: BroadcastReceiver) {
        try {
            activity?.let {
                LocalBroadcastManager.getInstance(it).unregisterReceiver(receiver)
            }
        } catch (e: java.lang.Exception) {
            e.printStackTrace()
        }
    }
}