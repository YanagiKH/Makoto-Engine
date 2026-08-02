from conan import ConanFile
from conan.tools.cmake import CMake, CMakeDeps, CMakeToolchain, cmake_layout
from conan.tools.files import copy
import os


class MakotoEngineRecipe(ConanFile):
    name = "makoto-engine"
    version = "1.0.0"
    license = "MIT"
    url = "https://github.com/YanagiKH/Makoto-Engine"
    homepage = url
    description = "Engine-agnostic 3D character motion and collision motor"
    settings = "os", "compiler", "build_type", "arch"
    options = {"shared": [True, False], "fPIC": [True, False]}
    default_options = {"shared": True, "fPIC": True}
    exports_sources = "CMakeLists.txt", "cmake/*", "include/*", "src/*", "LICENSE"

    def config_options(self):
        if self.settings.os == "Windows":
            self.options.rm_safe("fPIC")

    def configure(self):
        if self.options.shared:
            self.options.rm_safe("fPIC")

    def layout(self):
        cmake_layout(self)

    def generate(self):
        dependencies = CMakeDeps(self)
        dependencies.generate()
        toolchain = CMakeToolchain(self)
        toolchain.variables["MAKOTO_BUILD_SHARED"] = self.options.shared
        toolchain.variables["MAKOTO_BUILD_TESTS"] = False
        toolchain.variables["MAKOTO_BUILD_EXAMPLES"] = False
        toolchain.generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def package(self):
        copy(self, "LICENSE", src=self.source_folder,
             dst=os.path.join(self.package_folder, "licenses"))
        cmake = CMake(self)
        cmake.install()

    def package_info(self):
        self.cpp_info.libs = ["makoto_engine"]
        self.cpp_info.set_property("cmake_file_name", "MakotoEngine")
        self.cpp_info.set_property("cmake_target_name", "Makoto::Engine")

