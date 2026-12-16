// ROCLIC
declare const React: {
    createElement: (type: string | (() => unknown), props?: object, text?: string) => unknown
    useState: (value: CounterState) => [CounterState, (change: typeof nextCount) => void]
}
declare const ReactDOM: {
    createRoot: (element: HTMLElement) => { render: (component: unknown) => void }
    flushSync: (render: () => void) => void
}

// ROCLIC
function Counter() {
    const [state, update] = React.useState(initial)
    return React.createElement("button", { onClick: () => update(nextCount) }, formatCount(state))
}

if (mount && mount.dataset.variant === "react") {
    const root = ReactDOM.createRoot(mount)
    ReactDOM.flushSync(() => root.render(React.createElement(Counter)))
}
// ROCLIC
