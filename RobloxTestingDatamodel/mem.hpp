#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <tlhelp32.h>
#include <cstdint>
#include <string>
#include <stdexcept>
#include <type_traits>
#include <iostream>


namespace mem {
    namespace detail {
        inline HANDLE g_proc = nullptr;
    }

    inline bool is_open() {
        return detail::g_proc && detail::g_proc != INVALID_HANDLE_VALUE;
    }

    inline void close() {
        if (is_open()) {
            ::CloseHandle(detail::g_proc);
            detail::g_proc = nullptr;
        }
    }

    inline void open(DWORD pid,
        DWORD access = PROCESS_VM_READ | PROCESS_VM_WRITE |
        PROCESS_VM_OPERATION | PROCESS_QUERY_INFORMATION)
    {
        close();
        HANDLE h = ::OpenProcess(access, FALSE, pid);
        if (!h || h == INVALID_HANDLE_VALUE) {
            throw std::runtime_error("mem::open: OpenProcess failed");
        }
        detail::g_proc = h;
    }

    inline DWORD find_process_id(const std::wstring& name) {
        HANDLE snap = ::CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) {
            throw std::runtime_error("mem::find_process_id: CreateToolhelp32Snapshot failed");
        }
        PROCESSENTRY32W pe{};
        pe.dwSize = sizeof(pe);
        if (!::Process32FirstW(snap, &pe)) {
            ::CloseHandle(snap);
            throw std::runtime_error("mem::find_process_id: Process32FirstW failed");
        }
        DWORD pid = 0;
        do {
            if (name == pe.szExeFile) {
                pid = pe.th32ProcessID;
                break;
            }
        } while (::Process32NextW(snap, &pe));
        ::CloseHandle(snap);
        if (pid == 0) {
            throw std::runtime_error("mem::find_process_id: process not found");
        }
        return pid;
    }

    inline void open(const std::wstring& process_name,
        DWORD access = PROCESS_VM_READ | PROCESS_VM_WRITE |
        PROCESS_VM_OPERATION | PROCESS_QUERY_INFORMATION)
    {
        DWORD pid = find_process_id(process_name);
        open(pid, access);
    }

    template <class T>
    inline void write(uintptr_t address, const T& value) {
        static_assert(std::is_trivially_copyable_v<T>, "mem::write<T>: T must be trivially copyable");
        if (!is_open()) throw std::runtime_error("mem::write: process not open");
        SIZE_T written = 0;
        if (!::WriteProcessMemory(detail::g_proc,
            reinterpret_cast<LPVOID>(address),
            &value, sizeof(T), &written) || written != sizeof(T))
        {
            throw std::runtime_error("mem::write: WriteProcessMemory failed");
        }
    }

    template <class T>
    inline T read(uintptr_t address) {
        static_assert(std::is_trivially_copyable_v<T>, "mem::read<T>: T must be trivially copyable");
        if (!is_open()) throw std::runtime_error("mem::read: process not open");
        T out{};
        SIZE_T readBytes = 0;
        if (!::ReadProcessMemory(detail::g_proc,
            reinterpret_cast<LPCVOID>(address),
            &out, sizeof(T), &readBytes) || readBytes != sizeof(T))
        {
            DWORD err = GetLastError();
            std::cerr << "ReadProcessMemory failed at 0x"
                << std::hex << address
                << " (err=" << std::dec << err << ")\n";
            return T{};
        }
        return out;
    }

    inline std::string read_string(uintptr_t address, size_t maxLength = 256) {
        if (!is_open()) throw std::runtime_error("mem::read_string: process not open");
        std::string result(maxLength, '\0');
        SIZE_T bytesRead = 0;
        if (!::ReadProcessMemory(detail::g_proc,
            reinterpret_cast<LPCVOID>(address),
            result.data(), maxLength, &bytesRead))
        {
            DWORD err = GetLastError();
            throw std::runtime_error("mem::read_string: ReadProcessMemory failed with error " + std::to_string(err));
        }
        result.resize(strnlen(result.c_str(), bytesRead));
        return result;
    }

    inline uintptr_t get_base_address(const std::wstring& module_name = L"") {
        if (!is_open()) throw std::runtime_error("mem::get_base_address: process not open");
        MODULEENTRY32W modEntry{};
        modEntry.dwSize = sizeof(modEntry);
        HANDLE snap = ::CreateToolhelp32Snapshot(
            TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32,
            ::GetProcessId(detail::g_proc));
        if (snap == INVALID_HANDLE_VALUE) {
            throw std::runtime_error("mem::get_base_address: CreateToolhelp32Snapshot failed");
        }
        uintptr_t baseAddr = 0;
        if (::Module32FirstW(snap, &modEntry)) {
            do {
                if (module_name.empty() || module_name == modEntry.szModule) {
                    baseAddr = reinterpret_cast<uintptr_t>(modEntry.modBaseAddr);
                    break;
                }
            } while (::Module32NextW(snap, &modEntry));
        }
        ::CloseHandle(snap);
        if (baseAddr == 0) {
            throw std::runtime_error("mem::get_base_address: module not found");
        }
        return baseAddr;
    }
}
