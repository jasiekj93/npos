#pragma once

/**
 * @file FileHash.hpp
 * @author Adrian Szczepanski
 * @date 19-11-2026
 */

#include <etl/span.h>
#include <etl/string_view.h>

#include <libnpos/kernel/ipc/Service.hpp>
#include <libnpos/kernel/ipc/MessageStore.hpp>

#include <libnpos/sys/dev/Api.hpp>
#include <libnpos/sys/fs/Api.hpp>
#include <libnpos/mdlwr/dev/Api.hpp>
#include <libnpos/mdlwr/fs/utils/Path.hpp>

namespace npos::mdlwr::dev::service
{
    class FileHash : public kernel::ipc::Service
    {
    public:
        static constexpr size_t HASH_SIZE = 32;

        FileHash(Api& api, etl::string_view hashName, etl::span<uint8_t> buffer);

        void handleRequest(kernel::ipc::Message& message) override;
        void handleResponse(kernel::ipc::Message& message) override;
        bool acceptsRequest(kernel::ipc::Message::Type type) const override;

    protected:
        void onStat(npos::sys::fs::msg::Stat& response);
        void onTimer(npos::sys::dev::msg::Timer& response);
        void onDeviceOpen(npos::sys::dev::msg::Open& response);
        void onFileOpen(npos::sys::fs::msg::file::Open& response);
        void onFileRead(npos::sys::fs::msg::file::Read& response);
        void onHash(npos::sys::dev::msg::Hash& response);
        void onFileClose(npos::sys::fs::msg::file::Close& response);
        void onDeviceClose(npos::sys::dev::msg::Close& response);

        void readNext();

        // Ends the request with the status, but only after the file and the device are closed.
        void fail(msg::FileHash::Status status);

        // The closes are sent together, the request is answered when both of them are done.
        void closeResources();

        void keepFailure(msg::FileHash::Status status);
        void respond();

    private:
        etl::string_view hashName;
        etl::span<uint8_t> buffer;
        kernel::ipc::Oid hash = kernel::ipc::NULL_OID;
        kernel::ipc::MessageStore<msg::FileHash> currentRequest;
        npos::sys::fs::Info info;
        size_t remaining = 0;
        kernel::ipc::Oid file = kernel::ipc::NULL_OID;
        size_t readSize = 0;
        size_t chunkSize = 0;
        size_t timers = 0;
        bool openingDevice = false;
        bool lastChunk = false;
        msg::FileHash::Status result = msg::FileHash::Status::SUCCESS;
    };

    template<size_t BUFFER_SIZE>
    class FileHashStatic : public FileHash
    {
    public:
        FileHashStatic(Api& api, etl::string_view name)
            : FileHash(api, name, staticBuffer)
        {
        }

    private:
        etl::array<uint8_t, BUFFER_SIZE> staticBuffer;
    };
}
