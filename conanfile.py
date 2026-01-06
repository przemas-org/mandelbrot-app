from conan import ConanFile
from conan.tools.cmake import CMakeToolchain, CMake, cmake_layout, CMakeDeps


class mandelbrotAppRecipe(ConanFile):
    name = "mandelbrot_app"
    version = "1.0"
    package_type = "application"

    # Optional metadata
    license = "<Put the package license here>"
    author = "<Put your name here> <And your email here>"
    url = "<Package recipe repository url here, for issues about the package>"
    description = "<Description of dynamic_axis package here>"
    topics = ("<Put some tag here>", "<here>", "<and here>")

    # Binary configuration
    settings = "os", "compiler", "build_type", "arch"

    # Options
    options = {
        "build_testing": [True, False],
        "with_tracy": [True, False],
    }
    default_options = {
        "build_testing": True,
        "thread_lib/*:with_tracy": False,
        "mandelbrot_set/*:with_tracy": False,
        "with_tracy": False,
    }

    # Sources are located in the same place as this recipe, copy them to the recipe
    exports_sources = "CMakeLists.txt", "src/*", "tests/*"

    def requirements(self):
        self.requires("thread_lib/1.0")
        self.requires("mandelbrot_set/1.0")
        if self.options.build_testing:
            self.test_requires("gtest/1.14.0")

            # Tracy is optional AND only supported on x86_64
        if self.options.with_tracy:
            if self.settings.arch == "x86_64":
                self.requires("tracy/0.12.2")
            else:
                self.output.warning(
                    "with_tracy=True ignored: tracy is only supported on x86_64"
                )

    def layout(self):
        cmake_layout(self)

    def generate(self):
        deps = CMakeDeps(self)
        deps.generate()
        tc = CMakeToolchain(self)
        tc.variables["WITH_TRACY"] = bool(self.options.with_tracy and self.settings.arch == "x86_64")
        tc.generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def package(self):
        cmake = CMake(self)
        cmake.install()




