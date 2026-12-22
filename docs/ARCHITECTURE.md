# Chronicles engine
The engine owns simulation state independently of SDL presentation. The first prototype uses fixed 60 Hz simulation ticks and a 640x360 logical viewport. Future games share the engine but own their content. Networking, touch input, assets, and Android/iOS packaging are planned, not implemented. Future co-op will use authoritative simulation and explicit state serialization.
