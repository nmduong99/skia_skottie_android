# Lottie Image Replacer - Compose Implementation

## Overview
Complete Compose-based UI flow for selecting Lottie JSON file and replacing its images with user-picked photos.

## Architecture

### Screens
1. **HomeScreen** (`SkottieComposeDemo.kt`)
   - Pick Lottie JSON file
   - Parse image assets using LottieImageAssetParser
   - Pick images (exact count required)
   - Display thumbnails of picked images
   - Navigate to player screen

2. **LottiePlayerScreen** (`LottiePlayerScreen.kt`)
   - Display Lottie animation with replaced images
   - Play/Pause controls
   - AndroidView wrapper for SkottieGLSurfaceView
   - Proper lifecycle management

### Data Flow
```
User picks JSON → LottieImageAssetParser → imageAssets[]
User picks images → selectedImages[]
Validation: selectedImages.size == imageAssets.size
Click Continue → Save to ViewModel → Navigate to Player
Player loads: Lottie JSON + Image paths array
```

### Key Components

#### 1. HomeScreen
- **File Pickers:**
  - `ActivityResultContracts.GetContent()` - for JSON file
  - `ActivityResultContracts.PickMultipleVisualMedia(maxItems = 20)` - for images
  
- **UI Features:**
  - Step-by-step wizard interface
  - Image thumbnails with Coil AsyncImage
  - Real-time validation
  - Loading states
  - Error handling

- **State Management:**
  - `lottieFileUri: Uri?`
  - `lottieFileName: String?`
  - `imageAssets: List<LottieImageAsset>`
  - `selectedImages: List<Uri>`
  - `isLoading: Boolean`
  - `errorMessage: String?`

#### 2. LottiePlayerScreen
- **View Integration:**
  - AndroidView wraps SkottieGLSurfaceView
  - Proper lifecycle observation
  - Auto-play on load

- **Image Path Handling:**
  - Converts Uri → real file path using `toPath()` extension
  - Creates JSON array: `["path1", "path2", ...]`
  - Passes to SkottieGLSurfaceView.setSource()

- **Controls:**
  - Click anywhere to play/pause
  - FAB with play/pause icon
  - Back button to return to HomeScreen

#### 3. Data Model
**LottieProjectData** (`LottieProjectData.kt`)
```kotlin
@Parcelize
data class LottieProjectData(
    val lottieFileUri: Uri,
    val lottieFileName: String,
    val imageAssets: List<LottieImageAsset>,
    val selectedImageUris: List<Uri>
) : Parcelable {
    val isValid: Boolean
        get() = imageAssets.size == selectedImageUris.size && imageAssets.isNotEmpty()
}
```

#### 4. ViewModel
**SkottieViewModel** (`SkottieViewModel.kt`)
- Holds `lottieProjectData: StateFlow<LottieProjectData?>`
- Shared across screens via Activity scope
- Navigation passes data through ViewModel

### Navigation Flow
```kotlin
NavHost(startDestination = "home") {
    composable("home") {
        HomeScreen(navController, viewModel)
    }
    composable("player") {
        val projectData = viewModel.lottieProjectData.value
        if (projectData != null && projectData.isValid) {
            LottiePlayerScreen(
                navController,
                projectData.lottieFileUri,
                projectData.lottieFileName,
                projectData.imageAssets,
                projectData.selectedImageUris
            )
        }
    }
}
```

## Technical Details

### Dependencies
- **Compose**: Material3, Navigation
- **Coil**: Image loading (AsyncImage)
- **Parcelize**: Kotlin Android Extensions
- **DwSkottie**: Custom Skottie renderer module

### Image Loading Strategy
1. User picks images from Photo Picker
2. Store as `List<Uri>`
3. Display thumbnails in HomeScreen (Coil)
4. Convert to file paths in PlayerScreen (`toPath()`)
5. Pass as JSON array to native SkottieGLSurfaceView

### Lifecycle Management
- `DisposableEffect` tracks lifecycle
- Pause on `ON_PAUSE`
- Release on `ON_DESTROY`
- Proper cleanup to prevent memory leaks

### UI/UX Features
- ✅ Material Design 3
- ✅ Responsive layout
- ✅ Loading indicators
- ✅ Error messages
- ✅ Step-by-step wizard
- ✅ Image thumbnails
- ✅ Real-time validation
- ✅ Visual feedback
- ✅ Smooth animations (crossfade)

## Usage

### 1. Launch App
App opens to HomeScreen

### 2. Select Lottie JSON
- Click "Select JSON File"
- Choose .json file from storage
- App parses and shows image asset count

### 3. Select Images
- Click "Select Images"
- Photo Picker opens
- Select exact number of images required
- Thumbnails appear in list

### 4. Review & Continue
- Check each asset has corresponding image
- Click "Continue" button
- Navigate to Player screen

### 5. Play Animation
- Animation auto-plays with replaced images
- Click anywhere or FAB to pause/play
- Back button returns to HomeScreen

## Comparison with MainFragment2

### MainFragment2 (Old - View-based)
```kotlin
// Fragment with ViewBinding
val repeated = buildList { repeat(2) { addAll(viewModel.selectingMediaList.value) } }
val jsonString = "[${TextUtils.join(",", repeated.map { "\"${it.path}\"" })}]"
binding.skottieAnim.setSource(
    requireActivity().assets.open("json/lifestyle_1.json"),
    jsonString
)
```

### LottiePlayerScreen (New - Compose)
```kotlin
// Composable with AndroidView
val imagePaths = selectedImageUris.map { it.toPath(context) }
val jsonString = "[${TextUtils.join(",", imagePaths.map { "\"$it\"" })}]"
AndroidView(factory = { ctx ->
    SkottieGLSurfaceView(ctx).apply {
        context.contentResolver.openInputStream(lottieFileUri)?.use { 
            setSource(it, jsonString)
        }
    }
})
```

### Key Improvements
1. **User Control**: User picks JSON file (not hardcoded from assets)
2. **Validation**: Ensures correct number of images
3. **Preview**: Shows thumbnails before playing
4. **Modern UI**: Compose with Material3
5. **Type Safety**: Strong typing with data models
6. **Lifecycle**: Proper handling with DisposableEffect

## Future Enhancements
- [ ] Seek bar for scrubbing animation
- [ ] Loop toggle
- [ ] Export video
- [ ] Share animation
- [ ] Recent files list
- [ ] Image preview before pick
- [ ] Drag to reorder images
- [ ] Animation speed control
