package com.dw.skottieandroid

import android.text.TextUtils
import android.util.Log
import android.view.LayoutInflater
import android.view.ViewGroup
import androidx.fragment.app.activityViewModels
import com.dw.skottie.gl.SkottieGLSurfaceView
import com.dw.skottieandroid.base.BaseFragment
import com.dw.skottieandroid.vms.MainViewModel
import com.example.skottieandroid.databinding.FragmentMain2Binding
import java.io.File


class MainFragment2 : BaseFragment<FragmentMain2Binding>() {
    override fun initBinding(
        inflater: LayoutInflater,
        container: ViewGroup?
    ): FragmentMain2Binding {
        return FragmentMain2Binding.inflate(inflater, container, false)
    }

    private val viewModel: MainViewModel by activityViewModels()

    override fun onDestroy() {
        binding.skottieAnim.pause()
        binding.skottieAnim.release()
        super.onDestroy()
    }

    override fun initView() {
        val repeated = buildList { repeat(2) { addAll(viewModel.selectingMediaList.value) } }
        val jsonString = "[${TextUtils.join(",", repeated.map { "\"${it.path}\"" })}]"

        Log.d("www", jsonString)

        val path = requireContext().getExternalFilesDir("videos")
        if (path?.exists()?.not() == true)
            path.mkdirs()
        Log.d("www", "path $path")
        val anim = binding.skottieAnim

        binding.skottieAnim.post {
            anim.setSource(
                requireActivity().assets.open("json/storymaker17.json"),
                jsonString
            )
        }

        anim.setOnClickListener {
            if ((it as SkottieGLSurfaceView).isPlaying())
                it.pause()
            else it.play()
        }
//        anim.addListener(object : Animator.AnimatorListener {
//            override fun onAnimationStart(animation: Animator) {
//            }
//
//            override fun onAnimationEnd(animation: Animator) {
//            }
//
//            override fun onAnimationCancel(animation: Animator) {
//            }
//
//            override fun onAnimationRepeat(animation: Animator) {
//            }
//
//        })
    }
}