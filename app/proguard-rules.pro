# Android framework entry points and JNI symbols must retain stable names.
-keep public class com.terracore.reactor.MainActivity { public *; }
-keep public class com.terracore.reactor.ReactorApplication { public *; }
-keepclasseswithmembernames,includedescriptorclasses class * {
    native <methods>;
}

# Filament loads native bindings and callback implementations through JNI.
-keep class com.google.android.filament.** { *; }
-keep class com.google.android.filament.gltfio.** { *; }
-keep class com.google.android.filament.utils.** { *; }

# Preserve annotation metadata used by Android/JSON/reflection APIs.
-keepattributes *Annotation*,Signature,InnerClasses,EnclosingMethod
-dontwarn javax.annotation.**
-dontwarn org.jetbrains.annotations.**
