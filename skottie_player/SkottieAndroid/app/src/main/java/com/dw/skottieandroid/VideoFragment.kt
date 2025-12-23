package com.dw.skottieandroid

import android.animation.Animator
import android.net.Uri
import android.text.TextUtils
import android.util.Log
import android.view.LayoutInflater
import android.view.ViewGroup
import androidx.fragment.app.activityViewModels
import com.dw.skottie.SkottieView
import com.dw.skottie.gl.SkottieGLSurfaceView
import com.dw.skottieandroid.base.BaseFragment
import com.dw.skottieandroid.vms.MainViewModel
import com.example.skottieandroid.databinding.FragmentMain2Binding
import com.example.skottieandroid.databinding.FragmentMainBinding
import com.google.android.exoplayer2.DefaultRenderersFactory
import com.google.android.exoplayer2.ExoPlayer
import com.google.android.exoplayer2.MediaItem
import com.google.android.exoplayer2.Player
import com.google.android.exoplayer2.analytics.AnalyticsListener
import com.google.android.exoplayer2.decoder.DecoderCounters
import com.google.android.exoplayer2.mediacodec.MediaCodecSelector
import com.google.android.exoplayer2.mediacodec.MediaCodecUtil
import com.google.android.exoplayer2.util.MimeTypes

class VideoFragment : BaseFragment<FragmentMain2Binding>() {
    override fun initBinding(
        inflater: LayoutInflater,
        container: ViewGroup?
    ): FragmentMain2Binding {
        return FragmentMain2Binding.inflate(inflater, container, false)
    }

    private val viewModel: MainViewModel by activityViewModels()

    override fun initView() {
//        binding.videoView.isOpaque = false

        val mediaCodecSelector = MediaCodecSelector { mimeType, requiresSecure, requiresTunneling ->
            val codecs = MediaCodecUtil.getDecoderInfos(
                mimeType,
                requiresSecure,
                requiresTunneling
            )

            if (mimeType == MimeTypes.VIDEO_VP9) {
                // Loại toàn bộ VP9 hardware decoder
                codecs.filterNot {
                    it.name.contains("vp9", ignoreCase = true)
                }
            } else {
                codecs
            }
        }

        val renderersFactory = DefaultRenderersFactory(requireContext())
            .setExtensionRendererMode(DefaultRenderersFactory.EXTENSION_RENDERER_MODE_PREFER)
            .setMediaCodecSelector(mediaCodecSelector)

        val player = ExoPlayer.Builder(requireContext(), renderersFactory).build()

// 3) Attach the TextureView to player (TextureView path)
//        player.setVideoTextureView(binding.videoView)
        binding.videoView.player = player

// 4) Listener to confirm decoder chosen
        player.addAnalyticsListener(object : AnalyticsListener {


            override fun onRenderedFirstFrame(
                eventTime: AnalyticsListener.EventTime,
                output: Any,
                renderTimeMs: Long
            ) {
                Log.d("www Exo", "First frame rendered by: ${output::class.java.name}")
            }
            override fun onVideoDecoderInitialized(
                eventTime: AnalyticsListener.EventTime,
                decoderName: String,
                initializedTimestampMs: Long,
                initializationDurationMs: Long
            ) {
                Log.i("www DecoderCheck", "Video decoder used: $decoderName")
            }
        })

        player.addListener(object : Player.Listener {
            override fun onPlaybackStateChanged(playbackState: Int) {
                super.onPlaybackStateChanged(playbackState)
                Log.d("www", "onPlaybackStateChanged $playbackState")
            }
        })

// 5) Prepare and play (use your webm with alpha)
        val mediaItem = MediaItem.fromUri(Uri.parse("asset:///video/heart_flying.webm"))
        player.setMediaItem(mediaItem)
        player.prepare()
        player.play()

    }
}