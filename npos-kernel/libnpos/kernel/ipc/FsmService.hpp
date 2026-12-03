#pragma once

#include <libnpos/kernel/ipc/Service.hpp>

namespace npos::kernel::ipc
{
    class FsmService : public Service
    {
    public:
        class State
        {
        public:
            using ID = uint8_t;
            static constexpr ID NO_STATE_CHANGE = 0xFF;

            State(ID id, FsmService& fsm) : id(id), fsm(fsm) {}
            virtual ~State() = default;

            virtual void onEnter() {}
            virtual void onExit() {}

            virtual bool acceptsRequest(Message::Type) const { return false; }

            virtual ID handleRequest(Message&) { return id; }
            virtual ID handleResponse(Message&) { return id; }
            virtual ID handleUnknownRequest(Message& message);
            inline auto getId() const { return id; }

        protected:
            inline FsmService& getContext() { return fsm; }

        private:
            ID id;
            FsmService& fsm;
        };

        FsmService(Api& api, State* states[]);

        bool acceptsRequest(Message::Type type) const override;
        void handleRequest(Message& message) override;
        void handleResponse(Message& message) override;
        void handleUnknownRequest(Message& message) override;

        void start();
        void setState(State::ID id);

        inline auto getCurrentState() const { return currentState; }

    private:
        State** states;
        State* currentState = nullptr;
        bool isRunning = false;
    };
}