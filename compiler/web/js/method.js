	// An export whose first argument is a handle, as a method of its class.
	const method = (Class, name, f) => Object.defineProperty(Class.prototype, name, {
		value(...args) {
			return f(this, ...args);
		},
		writable: true,
		configurable: true,
	});
