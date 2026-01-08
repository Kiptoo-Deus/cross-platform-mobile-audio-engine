import SwiftUI

class AudioEngineController: ObservableObject {
    @Published var isRunning = false
    @Published var statusText = "Stopped"
    @Published var inputLatency = 0.0
    @Published var outputLatency = 0.0
    @Published var totalLatency = 0.0
    @Published var cpuLoad = 0.0
    
    private var engine: AudioEngineWrapper?
    private var timer: Timer?
    
    let sampleRate: Int32 = 48000
    let bufferSize: Int32 = 256
    let inputChannels: Int32 = 1
    let outputChannels: Int32 = 2
    
    init() {
        engine = AudioEngineWrapper()
    }
    
    func initialize() -> Bool {
        guard let engine = engine else { return false }
        
        let success = engine.initialize(
            withSampleRate: sampleRate,
            bufferSize: bufferSize,
            inputChannels: inputChannels,
            outputChannels: outputChannels
        )
        
        if success {
            statusText = "Initialized\n\(sampleRate) Hz, \(bufferSize) frames"
        } else {
            statusText = "Failed to initialize"
        }
        
        return success
    }
    
    func start() {
        guard let engine = engine else { return }
        
        if engine.start() {
            isRunning = true
            statusText = "Running"
            startMetricsUpdate()
        } else {
            statusText = "Failed to start"
        }
    }
    
    func stop() {
        guard let engine = engine else { return }
        
        engine.stop()
        isRunning = false
        statusText = "Stopped"
        stopMetricsUpdate()
    }
    
    func shutdown() {
        stop()
        engine?.shutdown()
    }
    
    private func startMetricsUpdate() {
        timer = Timer.scheduledTimer(withTimeInterval: 0.1, repeats: true) { [weak self] _ in
            self?.updateMetrics()
        }
    }
    
    private func stopMetricsUpdate() {
        timer?.invalidate()
        timer = nil
    }
    
    private func updateMetrics() {
        guard let engine = engine else { return }
        guard let metrics = engine.getLatencyMetrics() as? [NSNumber] else { return }
        
        if metrics.count >= 5 {
            DispatchQueue.main.async {
                self.inputLatency = metrics[0].doubleValue
                self.outputLatency = metrics[1].doubleValue
                self.totalLatency = metrics[2].doubleValue
                self.cpuLoad = metrics[4].doubleValue
            }
        }
    }
}

struct ContentView: View {
    @StateObject private var controller = AudioEngineController()
    
    var body: some View {
        VStack(spacing: 20) {
            Text("Audio Engine")
                .font(.largeTitle)
                .fontWeight(.bold)
                .padding(.top, 40)
            
            Text(controller.statusText)
                .font(.headline)
                .multilineTextAlignment(.center)
                .padding()
            
            VStack(alignment: .leading, spacing: 8) {
                Text(String(format: "Input Latency: %.2f ms", controller.inputLatency))
                Text(String(format: "Output Latency: %.2f ms", controller.outputLatency))
                Text(String(format: "Total Latency: %.2f ms", controller.totalLatency))
                Text(String(format: "CPU Load: %.1f%%", controller.cpuLoad * 100))
            }
            .font(.system(.body, design: .monospaced))
            .padding()
            .background(Color.gray.opacity(0.1))
            .cornerRadius(8)
            .padding(.horizontal)
            
            Spacer()
            
            VStack(spacing: 16) {
                Button(action: {
                    controller.start()
                }) {
                    Text("Start Audio")
                        .font(.headline)
                        .frame(maxWidth: .infinity)
                        .padding()
                        .background(controller.isRunning ? Color.gray : Color.blue)
                        .foregroundColor(.white)
                        .cornerRadius(10)
                }
                .disabled(controller.isRunning)
                .padding(.horizontal)
                
                Button(action: {
                    controller.stop()
                }) {
                    Text("Stop Audio")
                        .font(.headline)
                        .frame(maxWidth: .infinity)
                        .padding()
                        .background(controller.isRunning ? Color.red : Color.gray)
                        .foregroundColor(.white)
                        .cornerRadius(10)
                }
                .disabled(!controller.isRunning)
                .padding(.horizontal)
            }
            .padding(.bottom, 40)
        }
        .onAppear {
            _ = controller.initialize()
        }
        .onDisappear {
            controller.shutdown()
        }
    }
}
