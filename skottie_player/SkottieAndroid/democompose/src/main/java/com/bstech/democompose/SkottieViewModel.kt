package com.bstech.democompose

import androidx.lifecycle.ViewModel
import com.bstech.democompose.model.LottieProjectData
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow

class SkottieViewModel : ViewModel() {
    // Lottie project data
    private val _lottieProjectData = MutableStateFlow<LottieProjectData?>(null)
    val lottieProjectData: StateFlow<LottieProjectData?> = _lottieProjectData.asStateFlow()

    fun setLottieProjectData(data: LottieProjectData) {
        _lottieProjectData.value = data
    }

    private var _inputImgPaths = MutableStateFlow<List<String>>(emptyList())
    var inputImgPaths: StateFlow<List<String>> = _inputImgPaths

    fun setInputImgPaths(paths: List<String>) {
        _inputImgPaths.value = paths
    }

    private val _slideDurationMs = MutableStateFlow(0L)
    val slideDurationMs = _slideDurationMs.asStateFlow()

    fun setSlideDuration(durationMs: Long) {
        _slideDurationMs.value = durationMs
    }

    private val _bgIdx = MutableStateFlow(-1)
    val bgIdx = _bgIdx.asStateFlow()

    private val _progress = MutableStateFlow(0f)
    val progress = _progress.asStateFlow()

    private val _exportProgress = MutableStateFlow(0f)
    val exportProgress = _exportProgress.asStateFlow()

    fun setBg(value: Int) {
        _bgIdx.value = value
    }

    fun setProgress(value: Float) {
        _progress.value = value
    }

    fun setExportProgress(value: Float) {
        _exportProgress.value = value
    }

}