package com.dw.skottieandroid

import android.os.Build
import androidx.lifecycle.ViewModelProvider
import com.dw.skottieandroid.base.BaseActivity
import com.dw.skottieandroid.bean.StoryImage
import com.dw.skottieandroid.frags.SelectImageFragment
import com.dw.skottieandroid.media.bean.Media
import com.dw.skottieandroid.vms.MainViewModel
import com.example.skottieandroid.R
import com.example.skottieandroid.databinding.ActivityMainBinding
import com.tbruyelle.rxpermissions3.RxPermissions

class MainActivity : BaseActivity<ActivityMainBinding>() {
    private val rxPermissions by lazy {
        RxPermissions(this)
    }

    override fun initBinding(): ActivityMainBinding {
        return ActivityMainBinding.inflate(layoutInflater)
    }

    private val viewModel: MainViewModel by lazy {
        ViewModelProvider(this).get(MainViewModel::class.java)
    }

    override fun initView() {
        val NUM_IMAGES = 4
        val mediaList = ArrayList<StoryImage>().apply {
            repeat(NUM_IMAGES) {
                add(StoryImage())
            }
        }

        viewModel.createNewSelectingStoryImage(
            mediaList = mediaList as ArrayList<Media>
        )

        val PERMISSION_IMAGES = (if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            mutableListOf(android.Manifest.permission.READ_MEDIA_IMAGES)
        } else {
            mutableListOf(android.Manifest.permission.READ_EXTERNAL_STORAGE)
        }).toTypedArray()

//        if (true) {
//            replaceFragment(
//                fragment = TestSkottieFragment(),
//                idContainer = R.id.main_container
//            )
//            return
//        }
        val d = rxPermissions.requestEachCombined(*PERMISSION_IMAGES).subscribe { p ->
            if (p.granted) {
                replaceFragment(
                    fragment = SelectImageFragment(),
                    idContainer = R.id.main_container
                )
            }
        }
    }
}