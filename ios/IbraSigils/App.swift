// رموز الأسماء · IBRA SIGILS — برمجة وتطوير ابراهيم الخزرجي
import SwiftUI
import WebKit
import UIKit

@main
struct IbraSigilsApp: App {
    var body: some Scene {
        WindowGroup {
            WebContainer()
                .ignoresSafeArea(.container, edges: .bottom)
                .background(Color(red: 0.925, green: 0.937, blue: 0.933))
        }
    }
}

struct WebContainer: UIViewRepresentable {
    func makeCoordinator() -> Coordinator { Coordinator() }

    func makeUIView(context: Context) -> WKWebView {
        let cfg = WKWebViewConfiguration()
        cfg.userContentController.add(context.coordinator, name: "ibraSave")
        cfg.preferences.javaScriptCanOpenWindowsAutomatically = false
        let web = WKWebView(frame: .zero, configuration: cfg)
        web.navigationDelegate = context.coordinator
        web.uiDelegate = context.coordinator
        web.isOpaque = false
        web.backgroundColor = UIColor(red: 0.925, green: 0.937, blue: 0.933, alpha: 1)
        web.scrollView.contentInsetAdjustmentBehavior = .never
        context.coordinator.web = web
        if let dir = Bundle.main.url(forResource: "app", withExtension: nil) {
            web.loadFileURL(dir.appendingPathComponent("index.html"), allowingReadAccessTo: dir)
        }
        return web
    }

    func updateUIView(_ uiView: WKWebView, context: Context) {}

    final class Coordinator: NSObject, WKScriptMessageHandler, WKNavigationDelegate, WKUIDelegate {
        weak var web: WKWebView?

        // Files the page saves (PNG, SVG, TTF, JSON) open in the iOS share sheet:
        // Save Image, Save to Files, AirDrop, Instagram, …
        func userContentController(_ ucc: WKUserContentController, didReceive message: WKScriptMessage) {
            guard message.name == "ibraSave",
                  let body = message.body as? [String: Any],
                  let name = body["name"] as? String,
                  let b64 = body["b64"] as? String,
                  let data = Data(base64Encoded: b64) else { return }
            let mime = body["mime"] as? String ?? ""
            let safe = name.replacingOccurrences(of: "/", with: "_")
            let url = FileManager.default.temporaryDirectory.appendingPathComponent(safe)
            try? data.write(to: url, options: .atomic)
            var items: [Any] = [url]
            if mime == "image/png", let img = UIImage(data: data) { items = [img, url] }
            let vc = UIActivityViewController(activityItems: items, applicationActivities: nil)
            guard let root = web?.window?.rootViewController else { return }
            var top = root
            while let p = top.presentedViewController { top = p }
            if let pop = vc.popoverPresentationController, let v = web {
                pop.sourceView = v
                pop.sourceRect = CGRect(x: v.bounds.midX, y: v.bounds.midY, width: 1, height: 1)
                pop.permittedArrowDirections = []
            }
            top.present(vc, animated: true)
        }

        func webView(_ webView: WKWebView, decidePolicyFor action: WKNavigationAction,
                     decisionHandler: @escaping (WKNavigationActionPolicy) -> Void) {
            if let url = action.request.url, let s = url.scheme?.lowercased(), s == "http" || s == "https" {
                UIApplication.shared.open(url)
                decisionHandler(.cancel)
                return
            }
            decisionHandler(.allow)
        }

        func webView(_ webView: WKWebView, createWebViewWith configuration: WKWebViewConfiguration,
                     for action: WKNavigationAction, windowFeatures: WKWindowFeatures) -> WKWebView? {
            if let url = action.request.url { UIApplication.shared.open(url) }
            return nil
        }
    }
}
