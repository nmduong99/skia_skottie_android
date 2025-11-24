package com.dw.skottieandroid

import android.animation.Animator
import android.text.TextUtils
import android.util.Log
import android.view.LayoutInflater
import android.view.ViewGroup
import androidx.fragment.app.activityViewModels
import com.dw.skottie.SkottieView
import com.dw.skottieandroid.base.BaseFragment
import com.dw.skottieandroid.vms.MainViewModel
import com.example.skottieandroid.databinding.FragmentTestSkottieBinding
import java.io.File

class TestSkottieFragment : BaseFragment<FragmentTestSkottieBinding>() {
    override fun initBinding(inflater: LayoutInflater, container: ViewGroup?): FragmentTestSkottieBinding {
        return FragmentTestSkottieBinding.inflate(inflater, container, false)
    }

    private val viewModel: MainViewModel by activityViewModels()

    override fun onDestroy() {
        binding.skottieAnim.stop()
        super.onDestroy()
    }
    override fun initView() {

        val anim = binding.skottieAnim
        anim.setSource(requireActivity().assets.open("json/on1.json"))
        anim.setOnClickListener {
            if ((it as SkottieView).isPlaying)
                it.pause()
            else it.play()
        }
    }
}