package com.dw.skottieandroid

import android.animation.Animator
import android.text.TextUtils
import android.util.Log
import android.view.LayoutInflater
import android.view.ViewGroup
import androidx.fragment.app.activityViewModels
import com.dw.gl.GlFrameBufferObjectRenderer
import com.dw.skottie.SkottieView
import com.dw.skottieandroid.base.BaseFragment
import com.dw.skottieandroid.vms.MainViewModel
import com.example.skottieandroid.databinding.FragmentMainBinding
import java.io.File

class MainFragment : BaseFragment<FragmentMainBinding>() {
    override fun initBinding(inflater: LayoutInflater, container: ViewGroup?): FragmentMainBinding {
        return FragmentMainBinding.inflate(inflater, container, false)
    }

    private val viewModel: MainViewModel by activityViewModels()

    override fun onDestroy() {
        binding.skottieAnim.stop()
        super.onDestroy()
    }
    override fun initView() {
        val repeated = buildList { repeat(2) { addAll(viewModel.selectingMediaList.value) } }
        val jsonString = "[${TextUtils.join(",", repeated.map { "\"${it.path}\"" })}]"

        Log.d("www", jsonString)

        val anim = binding.skottieAnim

        Log.d("www", "start init ${System.currentTimeMillis()}")
        anim.setSource(requireActivity().assets.open("json/json_love.json_converted.json"), jsonString)
        anim.setOnClickListener {
            if ((it as SkottieView).isPlaying)
                it.pause()
            else it.play()
        }
        anim.addListener(object : Animator.AnimatorListener {
            override fun onAnimationStart(animation: Animator) {
            }

            override fun onAnimationEnd(animation: Animator) {
            }

            override fun onAnimationCancel(animation: Animator) {
            }

            override fun onAnimationRepeat(animation: Animator) {
            }

        })
    }
}