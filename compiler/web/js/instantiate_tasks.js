	stackPointer = instance.exports.__stack_pointer;
	stackLimit = instance.exports.__stack_limit ?? { value: 0 };
	idle = stackPointer.value;
	if (typeof WebAssembly.promising === "function") taskRun = WebAssembly.promising(instance.exports.mete_web_task_run);
