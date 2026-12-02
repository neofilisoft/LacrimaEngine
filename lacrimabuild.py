#!/usr/bin/env python3
import argparse
import subprocess
import os
import shutil
import sys
import platform

# Configuration
ENGINE_ROOT = os.path.dirname(os.path.abspath(__file__))
BUILD_DIR_BASE = os.path.join(ENGINE_ROOT, 'build')
DIST_DIR = os.path.join(ENGINE_ROOT, 'dist')
GAME_NAME = 'LacrimaGame'
GAME_EXE = f"{GAME_NAME}.exe" if platform.system() == 'Windows' else GAME_NAME

def run_command(cmd, cwd=None):
    print(f"Running: {' '.join(cmd)}")
    result = subprocess.run(cmd, cwd=cwd)
    if result.returncode != 0:
        print(f"Command failed with exit code {result.returncode}")
        sys.exit(result.returncode)

def get_build_dir(config):
    return BUILD_DIR_BASE

def configure(args):
    config = args.config
    build_dir = get_build_dir(config)
    os.makedirs(build_dir, exist_ok=True)
    cmd = ['cmake', '..', f'-DCMAKE_BUILD_TYPE={config}', '-G', 'Ninja', '-DLACRIMA_BUILD_GAME=ON']
    if args.target_os == 'android':
        cmd.extend(['-DCMAKE_SYSTEM_NAME=Android', '-DANDROID_ABI=arm64-v8a', f'-DCMAKE_TOOLCHAIN_FILE={os.environ.get("ANDROID_NDK_HOME", "C:/android-ndk")}/build/cmake/android.toolchain.cmake'])
    elif args.target_os == 'ios':
        cmd.extend(['-DCMAKE_SYSTEM_NAME=iOS', '-DCMAKE_OSX_DEPLOYMENT_TARGET=15.0'])
    run_command(cmd, cwd=build_dir)

def build(args):
    configure(args)
    config = args.config
    build_dir = get_build_dir(config)
    cmd = ['cmake', '--build', '.', '--config', config]
    run_command(cmd, cwd=build_dir)

def run(args):
    build(args)
    config = args.config
    build_dir = get_build_dir(config)
    exe_path = os.path.join(build_dir, 'source', 'game', GAME_EXE)
    if not os.path.exists(exe_path):
        print(f"Executable not found at {exe_path}")
        sys.exit(1)
    print(f"Starting {GAME_NAME}...")
    run_command([exe_path], cwd=ENGINE_ROOT)

def clean():
    for d in [BUILD_DIR_BASE, DIST_DIR]:
        if os.path.exists(d):
            print(f"Cleaning {d}...")
            shutil.rmtree(d)

def main():
    parser = argparse.ArgumentParser(description='Lacrima Engine Build Script')
    parser.add_argument('command', choices=['configure', 'build', 'run', 'clean', 'test', 'package'], help='Command to execute')
    parser.add_argument('--target-os', choices=['windows', 'android', 'ios'], default='windows', help='Target OS for cross-compilation')
    parser.add_argument('--config', choices=['Debug', 'Release', 'RelWithDebInfo', 'Shipping'], default='Debug', help='Build configuration')
    
    args = parser.parse_args()

    if args.command == 'clean':
        clean()
    elif args.command == 'configure':
        configure(args)
    elif args.command == 'build':
        build(args)
    elif args.command == 'run':
        run(args)
    else:
        print(f"Command '{args.command}' not fully implemented yet in this refactored script.")

if __name__ == '__main__':
    main()
